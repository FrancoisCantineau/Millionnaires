"""Small synthesis kit for the placeholder sounds: numpy and scipy only, no sample, no licence."""
import wave

import numpy as np
from scipy import signal

SR = 32000


class Hit(np.ndarray):
    """Samples of a short gesture: adding two of different lengths pads the shorter with silence."""

    def __add__(self, other):
        a, b = np.asarray(self), np.asarray(other)
        if a.ndim and b.ndim and len(a) != len(b):
            size = max(len(a), len(b))
            a, b = (np.pad(v, (0, size - len(v))) for v in (a, b))
        return (a + b).view(Hit)

    __radd__ = __add__


class Synth(object):
    """One sound being made: its own random generator, so each file is always rebuilt identical."""

    def __init__(self, seed, sr=SR):
        self.rng = np.random.default_rng(seed)
        self.sr = sr

    # -- sources ------------------------------------------------------------------------------
    def n(self, seconds):
        return int(round(seconds * self.sr))

    def t(self, seconds):
        return np.arange(self.n(seconds)) / self.sr

    def silence(self, seconds):
        return np.zeros(self.n(seconds))

    def white(self, seconds):
        return self.rng.standard_normal(self.n(seconds))

    def noise(self, seconds, slope=1.0):
        """Noise falling by 3 dB per octave x slope (1 pink, 2 brown), rms 1."""
        count = self.n(seconds)
        spectrum = np.fft.rfft(self.rng.standard_normal(count))
        freqs = np.fft.rfftfreq(count, 1.0 / self.sr)
        shape = 1.0 / np.maximum(freqs, 20.0) ** (slope / 2.0)
        shape[freqs < 12.0] = 0.0
        out = np.fft.irfft(spectrum * shape, count)
        return out / (np.std(out) + 1e-12)

    def tone(self, freq, seconds, shape="sine", phase=None):
        """freq: number or array (one value per sample)."""
        count = self.n(seconds)
        f = np.full(count, float(freq)) if np.isscalar(freq) else np.asarray(freq)[:count]
        ph = np.cumsum(f) / self.sr + (self.rng.random() if phase is None else phase)
        if shape == "sine":
            return np.sin(2 * np.pi * ph)
        if shape == "saw":     # soft saw: few harmonics, no harsh aliasing
            return sum(np.sin(2 * np.pi * ph * k) / k * (f * k < self.sr * 0.42) for k in range(1, 25)) * 0.6
        if shape == "square":
            return sum(np.sin(2 * np.pi * ph * k) / k * (f * k < self.sr * 0.42) for k in range(1, 26, 2)) * 1.1
        raise ValueError(shape)

    def wander(self, seconds, rate, low, high):
        """Slow random curve between low and high (rate: changes per second)."""
        count = self.n(seconds)
        points = max(4, int(seconds * rate) + 4)
        x = np.linspace(0, points - 1, count)
        values = self.rng.random(points)
        i = np.minimum(x.astype(int), points - 2)
        a = x - i
        a = a * a * (3 - 2 * a)
        return low + (high - low) * (values[i] * (1 - a) + values[i + 1] * a)

    def modal(self, seconds, base, ratios, decay, tilt=0.7, spread=0.0):
        """Struck object: decaying partials. Metal: inharmonic ratios, long decay. Wood: short."""
        t = self.t(seconds)
        out = np.zeros_like(t)
        for k, r in enumerate(ratios):
            f = base * r * (1 + spread * self.rng.uniform(-1, 1))
            if f > self.sr * 0.45:
                continue
            d = decay / (1 + tilt * k)
            out += np.sin(2 * np.pi * f * t + self.rng.uniform(0, 6.28)) * np.exp(-t / d) * self.rng.uniform(0.5, 1) / (1 + 0.35 * k)
        return (out * np.minimum(1, t / 0.0015)).view(Hit)

    # -- shaping ------------------------------------------------------------------------------
    def filt(self, x, kind, freq, order=2):
        top = self.sr * 0.49
        f = [min(max(v, 5.0), top) for v in freq] if isinstance(freq, (tuple, list)) else min(max(freq, 5.0), top)
        return signal.sosfilt(signal.butter(order, f, kind, fs=self.sr, output="sos"), x)

    def lp(self, x, f, order=2):
        return self.filt(x, "lowpass", f, order)

    def hp(self, x, f, order=2):
        return self.filt(x, "highpass", f, order)

    def bp(self, x, lo, hi, order=2):
        return self.filt(x, "bandpass", (lo, hi), order)

    def reson(self, x, f, q):
        b, a = signal.iirpeak(min(f, self.sr * 0.45), q, fs=self.sr)
        return signal.lfilter(b, a, x)

    def sweep_lp(self, x, curve, block=256):
        """Low-pass whose cutoff follows curve (array of Hz)."""
        out = np.zeros_like(x)
        z1 = z2 = 0.0
        for i in range(0, len(x), block):
            g = 1 - np.exp(-2 * np.pi * min(curve[min(i, len(curve) - 1)], self.sr * 0.45) / self.sr)
            seg, zi = signal.lfilter([g], [1, g - 1], x[i:i + block], zi=[z1 * (1 - g)])
            z1 = seg[-1]
            seg2, zi = signal.lfilter([g], [1, g - 1], seg, zi=[z2 * (1 - g)])
            z2 = seg2[-1]
            out[i:i + block] = seg2
        return out

    def env(self, seconds, attack, release, curve=1.0, hold=0.0):
        """Rise, hold, then exponential fall reaching silence at the end."""
        count = self.n(seconds)
        t = np.arange(count) / self.sr
        up = np.minimum(1, t / max(attack, 1e-4)) ** curve
        down = np.exp(-np.maximum(0, t - attack - hold) / max(release, 1e-4))
        tail = np.minimum(1, (count - np.arange(count)) / max(1, self.n(min(0.02, seconds / 4))))
        return up * down * tail

    def room(self, x, seconds=0.8, wet=0.25, dark=3000.0, predelay=0.012):
        """Cheap room: exponential noise tail, darker with time."""
        tail = self.lp(self.white(seconds) * np.exp(-self.t(seconds) * 6.0 / seconds), dark, 1)
        tail /= np.sqrt(np.sum(tail ** 2)) + 1e-12
        wetsig = signal.fftconvolve(np.concatenate([x, np.zeros(len(tail))]), tail)[:len(x) + len(tail)]
        wetsig = np.concatenate([np.zeros(self.n(predelay)), wetsig])
        dry = np.concatenate([x, np.zeros(len(wetsig) - len(x))])
        return dry + wet * wetsig

    def drive(self, x, amount):
        return np.tanh(x * amount) / np.tanh(amount)

    def put(self, base, x, at, gain=1.0):
        """Adds x into base at a time (s); what sticks out of the end is dropped."""
        i = self.n(at)
        end = min(len(base), i + len(x))
        if end > i:
            base[i:end] += x[:end - i] * gain
        return base

    def put_wrapped(self, base, x, at, gain=1.0):
        """Same, but the end comes back at the start: for loops."""
        i = self.n(at) % len(base)
        idx = (i + np.arange(len(x))) % len(base)
        np.add.at(base, idx, x * gain)
        return base

    def loop(self, x, fade=1.0):
        """Makes x loop without a click: its end is crossfaded into its start (shorter by fade)."""
        f = self.n(fade)
        a = np.linspace(0, 1, f)
        out = x[:-f].copy()
        out[:f] = x[:f] * np.sqrt(a) + x[-f:] * np.sqrt(1 - a)
        return out


def presence(x, sr, wanted=0.45):
    """Deep sounds get harmonics of their low end, or small speakers would play nothing at all.

    wanted: how much of the energy may stay under 60 Hz. Works in circle, so a loop stays a loop."""
    freqs = np.fft.rfftfreq(len(x), 1.0 / sr)

    def deep_share(v):
        power = np.abs(np.fft.rfft(v)) ** 2
        return power[freqs < 60].sum() / (power.sum() + 1e-12)

    if deep_share(x) <= wanted:
        return x
    low = np.fft.irfft(np.fft.rfft(x) * (freqs < 110), len(x))
    bent = np.tanh(5 * low / (np.max(np.abs(low)) + 1e-12) + 0.6)     # off-centre: even and odd harmonics
    # Fades in from 60 Hz and out above 400: warmth, not buzz.
    band = np.clip((freqs - 60) / 30, 0, 1) / (1 + (freqs / 400) ** 2)
    harmonics = np.fft.irfft(np.fft.rfft(bent) * band, len(x))
    harmonics *= np.std(x) / (np.std(harmonics) + 1e-12)
    out = x
    for gain in np.arange(0.1, 2.01, 0.1):
        out = x + gain * harmonics
        if deep_share(out) <= wanted:
            break
    return out


def tame(x, sr, limit_db=-11.0):
    """Turns down what would be louder than the rest at the same peak (a held beep against a click)."""
    n = max(1, int(0.05 * sr))
    power = np.convolve(x ** 2, np.ones(n) / n, "valid") if len(x) > n else np.array([np.mean(x ** 2)])
    loudest = 10 * np.log10(np.max(power) + 1e-12)
    return x * 10 ** (min(0.0, limit_db - loudest) / 20)


def normalize(x, peak_db=-3.0, rms_db=None):
    x = x - np.mean(x)
    peak = np.max(np.abs(x)) + 1e-12
    if rms_db is not None:
        x = x * (10 ** (rms_db / 20) / (np.sqrt(np.mean(x ** 2)) + 1e-12))
        limit = 10 ** (peak_db / 20)
        over = np.max(np.abs(x))
        return limit * np.tanh(x / limit) if over > limit else x
    return x * (10 ** (peak_db / 20) / peak)


def write(path, x, sr):
    data = (np.clip(x, -1, 1) * 32767).astype("<i2")
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(sr)
        f.writeframes(data.tobytes())
