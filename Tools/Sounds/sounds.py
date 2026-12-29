"""The placeholder sounds of the ship, one function each. See README.md.

@sound(group, attenuation, variants, loop, sr, peak / rms): the function gets a Synth `s` and the
variant index `v`, and returns the samples. Attenuations are made by Content/Python/ship_sounds:
2d (in the ears), close (a click, a page), room (a door, a machine), loud (a slam, a scream), far.
"""
import zlib

import numpy as np

from synth import Hit, Synth

REGISTRY = {}
METAL = (1.0, 1.51, 2.03, 2.74, 3.76, 4.95, 6.3, 7.9)
PLATE = (1.0, 1.27, 1.83, 2.11, 2.63, 3.41, 4.07, 5.2, 6.6)
GLASS = (1.0, 2.32, 4.25, 6.63, 9.38)


def sound(group, attenuation="room", variants=1, loop=False, sr=32000, peak=-3.0, rms=None):
    def register(fn):
        REGISTRY[fn.__name__] = dict(fn=fn, group=group, attenuation=attenuation, variants=variants,
                                     loop=loop, sr=sr, peak=peak, rms=rms)
        return fn
    return register


def render(name, v):
    d = REGISTRY[name]
    return d["fn"](Synth(zlib.crc32(("%s/%d" % (name, v)).encode()), d["sr"]), v)


def file_name(name, v):
    return name if REGISTRY[name]["variants"] == 1 else "%s_%02d" % (name, v + 1)


# ---- shared gestures ---------------------------------------------------------------------------

def thud(s, sec=0.5, f=70, drop=0.5, decay=0.12):
    """A weight falling: a low tone that sinks."""
    t = s.t(sec)
    return s.tone(f * (drop + (1 - drop) * np.exp(-t * 18)), sec, phase=0.0).view(Hit) * s.env(sec, 0.003, decay)


def click(s, lo=1500, hi=6000, ms=6):
    sec = max(0.02, ms / 1000 * 5)
    return (s.bp(s.white(sec), lo, hi) * s.env(sec, 0.0005, ms / 1000)).view(Hit)


def whoosh(s, sec, lo, hi, attack=0.4):
    """Air moving: noise whose colour rises then falls."""
    n = s.n(sec)
    x = np.linspace(0, 1, n)
    bell = np.where(x < attack, x / attack, (1 - x) / (1 - attack)) ** 1.5
    return s.sweep_lp(s.noise(sec, 0.6), lo + (hi - lo) * bell) * bell


def scrape(s, sec, lo, hi, rough=28, metal=None):
    """Something dragged: noise torn by a rough, irregular movement."""
    grip = s.lp(s.white(sec), rough)
    grip = np.clip(grip / (np.std(grip) + 1e-9) * 0.6 + 0.4, 0, 2)
    x = s.bp(s.white(sec), lo, hi) * grip
    if metal:
        x = x * 0.4 + sum(s.reson(x, metal * r, 35) for r in (1, 1.63, 2.41, 3.2)) * 2.0
    return x


def wet(s, sec, count, lo=250, hi=1400):
    """Bubbles and flesh: short tones that slide upwards."""
    out = s.silence(sec)
    for _ in range(count):
        d = s.rng.uniform(0.02, 0.09)
        t = s.t(d)
        f0 = s.rng.uniform(lo, hi)
        b = s.tone(f0 * (1 + s.rng.uniform(0.2, 1.4) * t / d), d) * np.sin(np.pi * t / d) ** 2
        s.put(out, b, s.rng.uniform(0, max(0.01, sec - d)), s.rng.uniform(0.2, 1))
    return out


def voice(s, sec, pitch, formants, breath=0.4, rough=0.0):
    """Throat: a buzzing source through moving formants. pitch: number or array."""
    n = s.n(sec)
    f = np.full(n, float(pitch)) if np.isscalar(pitch) else pitch
    f = f * (1 + 0.03 * s.wander(sec, 9, -1, 1))
    src = s.tone(f, sec, "saw") + breath * s.noise(sec, 0.6)
    if rough:
        src *= 1 + rough * s.tone(f * 0.5, sec, "square")
    out = np.zeros(n)
    for k, (fc, bw) in enumerate(formants):
        out += s.bp(src, fc - bw / 2, fc + bw / 2) / (1 + 0.5 * k)
    return out


def beep(s, f, sec, shape="sine"):
    return s.tone(f, sec, shape, 0.0) * s.env(sec, 0.004, sec * 3)


def speaker(s, x):
    """Through a small loudspeaker."""
    return s.drive(s.bp(x / (np.max(np.abs(x)) + 1e-9), 380, 3600), 2.2)


def hum(s, sec, base, partials, drift=0.004):
    f = base * (1 + drift * s.wander(sec, 0.5, -1, 1))
    return sum(s.tone(f * k, sec) * a for k, a in partials)


# ---- beds: the three worlds, then the special places -------------------------------------------
BED = dict(group="Ambience", attenuation="2d", loop=True, peak=-6)


@sound(rms=-32, **BED)
def bed_passenger(s, v):
    """Luxury: soft filtered air, a warm far chord slightly out of tune, crystal trembling."""
    d = 21
    air = s.lp(s.noise(d, 1.2), 900) * s.wander(d, 0.3, 0.7, 1)
    chord = sum(s.tone(f * (1 + 0.002 * s.wander(d, 0.2, -1, 1)), d) * s.wander(d, 0.25, 0, 1) for f in (110, 164.8, 220.6, 277.9, 329.0))
    x = s.loop(air * 0.7 + s.lp(chord, 600) * 0.16, 1.5)
    for _ in range(7):
        s.put_wrapped(x, s.modal(2.5, s.rng.uniform(1900, 3400), GLASS, 0.7), s.rng.uniform(0, 19), 0.02)
    return x


@sound(rms=-30, **BED)
def bed_crew(s, v):
    """Lived-in quarters: fan, water in the pipes, a compressor that hesitates."""
    d = 21
    fan = hum(s, d, 98, [(1, 0.5), (2, 0.3), (3, 0.13), (5, 0.05)]) * (1 + 0.12 * s.tone(6.3, d))
    air = s.bp(s.noise(d, 1), 150, 1600) * 0.8
    water = s.bp(s.noise(d, 0.6), 500, 1300) * s.wander(d, 0.4, 0, 1) ** 3 * 0.5
    x = s.loop(fan * 0.5 + air * 0.5 + water, 1.5)
    for _ in range(5):
        s.put_wrapped(x, s.modal(0.8, s.rng.uniform(180, 420), PLATE, 0.18), s.rng.uniform(0, 19), 0.12)
    return x


@sound(rms=-26, **BED)
def bed_industrial(s, v):
    """Behind the walls: turbines, a slow pump, sheet metal answering."""
    d = 21
    low = s.lp(s.noise(d, 2), 160) * 1.1
    turbine = hum(s, d, 47, [(1, 0.8), (2, 0.55), (3, 0.3), (4, 0.2), (7, 0.08), (11, 0.05)], 0.008)
    hiss = s.bp(s.noise(d, 0.4), 1800, 5200) * 0.09 * s.wander(d, 0.6, 0.3, 1)
    x = s.loop(low + turbine * 0.6 + hiss, 1.0)
    period = 20.0 / 12
    for i in range(12):
        s.put_wrapped(x, thud(s, 0.7, 62, 0.6, 0.18) + 0.25 * s.lp(s.modal(0.7, 210, PLATE, 0.2), 1500), i * period + s.rng.uniform(-0.02, 0.02), 0.9)
        s.put_wrapped(x, s.bp(s.noise(0.5, 0.5), 700, 3000) * s.env(0.5, 0.12, 0.12), i * period + 0.75, 0.16)
    return x


@sound(rms=-29, **BED)
def bed_duct(s, v):
    """Crawl spaces: air whistling in a narrow pipe, the ship heard through metal."""
    d = 19
    src = s.noise(d, 0.8)
    whistle = sum(s.reson(src, f, 18) * s.wander(d, 0.5, 0.1, 1) for f in (143, 291, 433, 588, 870)) * 2.2
    return s.loop(whistle + s.lp(s.noise(d, 2), 120) * 0.8, 1.5)


@sound(rms=-31, **BED)
def bed_medbay(s, v):
    d = 17
    neon = hum(s, d, 100, [(1, 0.25), (2, 0.4), (4, 0.18), (6, 0.12), (10, 0.05)], 0.001)
    return s.loop(neon * 0.35 + s.bp(s.noise(d, 0.9), 300, 2600) * 0.5 + s.tone(1240, d) * 0.012 * s.wander(d, 1, 0, 1), 1.2)


@sound(rms=-28, **BED)
def bed_hold(s, v):
    """Cargo holds, cold rooms: a huge cold volume."""
    d = 21
    x = s.lp(s.noise(d, 1.8), 260) + hum(s, d, 36, [(1, 0.7), (2, 0.4), (3, 0.2)], 0.01) * 0.6
    x = s.loop(x + s.bp(s.noise(d, 1), 200, 700) * 0.4 * s.wander(d, 0.25, 0, 1), 1.5)
    for _ in range(4):
        far = s.lp(s.room(s.modal(1.2, s.rng.uniform(90, 160), PLATE, 0.6), 2.2, 1.6, 900), 700)
        s.put_wrapped(x, far, s.rng.uniform(0, 19), 0.22)
    return x


@sound(rms=-31, **BED)
def bed_garden(s, v):
    """Hydroponics: damp air, irrigation, drops."""
    d = 21
    x = s.loop(s.bp(s.noise(d, 0.9), 250, 2200) * 0.5 + s.bp(s.noise(d, 0.3), 1200, 4200) * 0.22 * s.wander(d, 0.7, 0.3, 1)
               + hum(s, d, 120, [(1, 0.15), (2, 0.1)]), 1.5)
    for _ in range(46):
        s.put_wrapped(x, wet(s, 0.12, 1, 700, 2200), s.rng.uniform(0, 19), s.rng.uniform(0.1, 0.5))
    return x


@sound(rms=-28, **BED)
def bed_metro(s, v):
    d = 21
    gust = s.wander(d, 0.25, 0.25, 1)
    x = s.bp(s.noise(d, 1.5), 60, 500) * gust + s.reson(s.noise(d, 1), 190, 9) * 1.2 * gust
    return s.loop(x + hum(s, d, 50, [(1, 0.1), (2, 0.25), (3, 0.08), (6, 0.05)]) * 0.5, 1.5)


@sound(rms=-41, **BED)
def bed_dead(s, v):
    """No power: nothing left but the hull and your own ears."""
    d = 21
    x = s.loop(s.lp(s.noise(d, 2), 90) * 0.8 + s.bp(s.noise(d, 0.8), 400, 1500) * 0.1, 1.5)
    for _ in range(3):
        s.put_wrapped(x, s.lp(s.room(s.modal(2.0, s.rng.uniform(60, 110), PLATE, 1.0), 2, 1.2, 600), 500), s.rng.uniform(0, 19), 0.5)
    return x


@sound("Ambience", "2d", loop=True, rms=-27)
def layer_heartbeat(s, v):
    x = s.silence(4.0)
    for i in range(4):
        s.put_wrapped(x, thud(s, 0.3, 58, 0.6, 0.07), i * 1.0)
        s.put_wrapped(x, thud(s, 0.3, 48, 0.6, 0.06), i * 1.0 + 0.27, 0.7)
    return s.lp(x, 180)


@sound("Ambience", "2d", loop=True, rms=-35)
def layer_breath(s, v):
    """The player's own breath when afraid."""
    x = s.silence(9.0)
    for i in range(4):
        inh = s.bp(s.noise(1.0, 0.4), 900, 3800) * np.sin(np.pi * np.linspace(0, 1, s.n(1.0))) ** 1.6
        exh = s.bp(s.noise(1.1, 0.8), 350, 1900) * np.sin(np.pi * np.linspace(0, 1, s.n(1.1)) ** 0.7) ** 1.4
        at = i * 2.25 + s.rng.uniform(0, 0.08)
        s.put_wrapped(x, inh * (1 + 0.25 * s.wander(1.0, 14, -1, 1)), at, 0.7)
        s.put_wrapped(x, exh, at + 1.02)
    return x


@sound(rms=-31, **BED)
def layer_dread(s, v):
    """Two low tones that do not agree, for when things go wrong."""
    d = 21
    x = s.tone(41.2, d) + s.tone(43.6, d) * 0.9 + s.tone(58.3, d) * 0.5 * s.wander(d, 0.3, 0, 1)
    choir = sum(s.tone(f * (1 + 0.006 * s.wander(d, 0.6, -1, 1)), d) for f in (233, 247, 262, 277)) * s.wander(d, 0.2, 0, 1) ** 2
    return s.loop(x * 0.6 + s.lp(choir, 500) * 0.1, 2)


@sound(rms=-39, **BED)
def layer_whispers(s, v):
    """Voices in the ventilation: no word can be understood, on purpose."""
    d = 15
    x = s.silence(d)
    for _ in range(26):
        sec = s.rng.uniform(0.12, 0.4)
        f = s.rng.uniform(900, 2800)
        s.put_wrapped(x, s.bp(s.noise(sec, 0.3), f * 0.75, f * 1.3) * np.sin(np.pi * np.linspace(0, 1, s.n(sec))), s.rng.uniform(0, d), s.rng.uniform(0.2, 1))
    return x


# ---- scares ------------------------------------------------------------------------------------

@sound("Scares", "far", 3)
def scare_hull_groan(s, v):
    d = s.rng.uniform(3.0, 4.5)
    f = s.rng.uniform(48, 85) * (1 + 0.35 * s.wander(d, 1.2, -1, 1))
    x = s.lp(s.drive(s.tone(f, d, "saw") * (1 + 0.8 * s.lp(s.white(d), 20) * 3), 2), 700)
    x += sum(s.reson(x, r, 25) for r in (173, 266, 391)) * 1.5
    return s.room(x * np.sin(np.pi * np.linspace(0, 1, len(x))) ** 1.3, 2.4, 1.0, 1200)


@sound("Scares", "loud", 3)
def scare_metal_knock(s, v):
    x = s.silence(2.0)
    at = 0.0
    for _ in range(int(s.rng.integers(2, 5))):
        s.put(x, s.modal(0.5, 165 + 30 * v, PLATE, 0.16) + thud(s, 0.3, 90), at, s.rng.uniform(0.6, 1))
        at += s.rng.uniform(0.22, 0.45)
    return s.room(x, 1.5, 0.7, 2200)


@sound("Scares", "far", 2)
def scare_distant_door(s, v):
    x = s.silence(1.8)
    s.put(x, s.lp(scrape(s, 0.7, 200, 1500, metal=310), 1200), 0, 0.3)
    s.put(x, thud(s, 0.8, 55, 0.5, 0.25) * 1.4 + s.modal(1.0, 95, PLATE, 0.4), 0.72)
    return s.lp(s.room(x, 2.8, 1.5, 900), 1100)


@sound("Scares", "loud", 3)
def scare_pipe_ping(s, v):
    x = s.silence(1.6)
    for i in range(int(s.rng.integers(1, 4))):
        s.put(x, s.modal(1.2, s.rng.uniform(620, 1100), METAL, 0.35), i * s.rng.uniform(0.14, 0.4), s.rng.uniform(0.4, 1))
    return s.room(x, 1.4, 0.6, 3200)


@sound("Scares", "loud", 3)
def scare_vent_skitter(s, v):
    """Something with too many legs runs in the duct."""
    d = 1.6
    x = s.silence(d)
    at = 0.05
    while at < d - 0.2:
        s.put(x, s.modal(0.12, s.rng.uniform(420, 760), PLATE, 0.03) + click(s, 1800, 6000, 3), at, s.rng.uniform(0.3, 1) * np.sin(np.pi * at / d))
        at += s.rng.uniform(0.028, 0.075)
    return s.room(x, 0.9, 0.7, 2600)


@sound("Scares", "loud", 2)
def scare_steps_above(s, v):
    x = s.silence(3.2)
    at = 0.1
    for _ in range(5):
        s.put(x, s.lp(thud(s, 0.4, 85, 0.6, 0.09) + 0.4 * s.modal(0.4, 130, PLATE, 0.12), 700), at, s.rng.uniform(0.7, 1))
        at += s.rng.uniform(0.5, 0.64)
    return s.lp(s.room(x, 1.0, 0.6, 900), 800)


@sound("Scares", "room", 3)
def scare_whisper(s, v):
    """Not words: the shape of a sentence."""
    d = 1.7
    x = s.silence(d)
    at = 0.05
    while at < d - 0.3:
        sec = s.rng.uniform(0.08, 0.24)
        f = s.rng.uniform(700, 2400)
        syl = s.bp(s.noise(sec, 0.3), f * 0.8, f * 1.25) + 0.5 * s.bp(s.noise(sec, 0), 3500, 7000)
        s.put(x, syl * np.sin(np.pi * np.linspace(0, 1, len(syl))) ** 0.8, at, s.rng.uniform(0.4, 1))
        at += sec + s.rng.uniform(0.0, 0.07)
    return s.room(x, 0.7, 0.3, 4000)


@sound("Scares", "room", 2)
def scare_glass(s, v):
    """Passenger decks: glasses touching each other on an empty bar."""
    x = s.silence(1.6)
    for _ in range(3 + 2 * v):
        s.put(x, s.modal(1.0, s.rng.uniform(1700, 3100), GLASS, 0.35), s.rng.uniform(0, 0.5), s.rng.uniform(0.3, 1))
    return s.room(x, 1.2, 0.35, 5000)


@sound("Scares", "loud", 1)
def scare_music_box(s, v):
    """Passenger decks: a few notes that slow down and stop. The melody is improvised here."""
    x = s.silence(6.5)
    at = 0.1
    for i, k in enumerate((0, 7, 3, 10, 8, 3, 2, -1)):
        s.put(x, s.modal(1.8, 880 * 2 ** (k / 12) * (1 + s.rng.uniform(-0.006, 0.006)), (1, 3.01, 6.2), 0.5), at, 0.8)
        at += 0.32 * 1.17 ** i
    return s.room(x, 1.8, 0.6, 3500)


@sound("Scares", "loud", 2)
def scare_chair_drag(s, v):
    d = 1.0 + 0.4 * v
    x = scrape(s, d, 250, 2600, 40, 360 + 60 * v) * np.sin(np.pi * np.linspace(0, 1, s.n(d))) ** 0.5
    return s.room(x, 1.0, 0.5, 2500)


# ---- creatures ---------------------------------------------------------------------------------
THROAT = ((320, 200), (760, 260), (1500, 500), (2700, 900))


@sound("Creatures", "room", 3)
def creature_breath(s, v):
    """Heard before it is seen: a wet, too long breath."""
    d = 2.3
    half = np.sin(np.pi * np.linspace(0, 1, s.n(d)) ** (0.8 + 0.2 * v)) ** 1.3
    x = voice(s, d, 38 + 5 * v, THROAT, 2.4, 0.3) * half * (1 + 0.4 * s.wander(d, 16, -1, 1))
    return s.room(x + wet(s, d, 9, 200, 600) * 0.12, 0.6, 0.2, 2500)


@sound("Creatures", "room", 4)
def creature_click(s, v):
    """Clicks in the throat, like something counting."""
    x = s.silence(1.1)
    at, gap = 0.02, s.rng.uniform(0.045, 0.09)
    for i in range(int(s.rng.integers(5, 11))):
        s.put(x, s.reson(click(s, 500, 4000, 4), 820 + 90 * v, 6) * 3 + click(s, 900, 3500, 3), at, 0.5 + 0.5 * np.sin(i))
        at += gap
        gap *= s.rng.uniform(0.95, 1.18)
    return s.room(x, 0.6, 0.3, 3000)


@sound("Creatures", "room", 4)
def creature_step(s, v):
    """Bare weight, then nails on the floor."""
    x = s.silence(0.45)
    s.put(x, thud(s, 0.3, 78, 0.6, 0.06) + 0.5 * s.lp(s.noise(0.3, 1), 500) * s.env(0.3, 0.004, 0.05), 0)
    for i in range(3):
        s.put(x, click(s, 1700, 5500, 3), 0.03 + i * s.rng.uniform(0.012, 0.03), 0.35)
    return x


def scream(s, d, f0, f1, rough, fold=1.0):
    n = s.n(d)
    u = np.linspace(0, 1, n)
    f = f0 + (f1 - f0) * np.sin(np.pi * u ** 0.6)
    x = voice(s, d, f, ((620, 320), (1300, 500), (2500, 900), (3900, 1200)), 1.2, rough)
    x += 0.6 * voice(s, d, f * 1.42 * fold, ((900, 400), (2100, 800)), 0.8, rough)
    return s.drive(x / (np.max(np.abs(x)) + 1e-9), 3.5) * np.minimum(1, u / 0.04) * (1 - u) ** 0.6


@sound("Creatures", "loud", 1)
def creature_notice(s, v):
    d = 1.0
    x = voice(s, d, 60 + 90 * np.linspace(0, 1, s.n(d)) ** 2, THROAT, 1.2, 0.6) * np.linspace(0, 1, s.n(d)) ** 0.7
    return s.room(np.concatenate([x, s.silence(0.1)]), 1.0, 0.4, 3000)


@sound("Creatures", "far", 2)
def creature_hunt(s, v):
    """The chase starts: this one must be heard two rooms away."""
    return s.room(scream(s, 1.7 + 0.2 * v, 170, 430 + 60 * v, 0.8), 2.0, 0.8, 2800)


@sound("Creatures", "loud", 2)
def creature_attack(s, v):
    return s.room(scream(s, 0.75, 260, 620 + 80 * v, 1.0, 0.94), 0.8, 0.35, 4000)


@sound("Creatures", "loud", 1)
def creature_freeze(s, v):
    """Caught by the light: bones locking one after the other."""
    x = s.silence(1.1)
    for i in range(11):
        s.put(x, s.modal(0.09, s.rng.uniform(500, 1500), (1, 1.7, 2.9), 0.018) + click(s, 1200, 5000, 4), 0.02 + 0.75 * (i / 11) ** 1.6, s.rng.uniform(0.4, 1))
    return s.room(x, 0.7, 0.35, 3000)


@sound("Creatures", "loud", 1)
def creature_unfreeze(s, v):
    x = s.silence(1.0)
    at = 0.0
    while at < 0.8:
        s.put(x, creature_step(s, 0), at, 0.3 + at)
        at += 0.13 - 0.08 * at
    return s.room(x, 0.6, 0.35, 2500)


@sound("Creatures", "room", 1)
def creature_reveal(s, v):
    """Just behind you: a breath in, then nothing."""
    d = 1.2
    x = s.bp(s.noise(d, 0.6), 500, 2600) * np.linspace(0, 1, s.n(d)) ** 2 + voice(s, d, 44, THROAT, 1.5, 0.4) * 0.5 * np.linspace(0, 1, s.n(d))
    return np.concatenate([x * np.minimum(1, (d - s.t(d)) / 0.03), s.silence(0.2)])


@sound("Creatures", "loud", 1)
def creature_retreat(s, v):
    d = 1.3
    x = voice(s, d, 150 - 85 * np.linspace(0, 1, s.n(d)), THROAT, 1.6, 0.5) * s.env(d, 0.03, 0.5)
    return s.room(x, 1.2, 0.6, 2200)


@sound("Creatures", "loud", 1)
def creature_shadowstep(s, v):
    x = s.silence(1.4)
    s.put(x, whoosh(s, 0.6, 80, 900, 0.7), 0, 0.7)
    s.put(x, s.lp(s.modal(0.8, 110, PLATE, 0.35) + thud(s, 0.6, 60, 0.5, 0.2), 900), 0.55)
    return s.lp(s.room(x, 1.8, 1.0, 1200), 1500)


@sound("Creatures", "loud", 3)
def creature_lure(s, v):
    """What a Mimic plays to make you come: knocks, a sob, a call without a word."""
    if v == 0:
        return scare_metal_knock(s, 1)
    if v == 1:
        x = s.silence(2.4)
        for i in range(4):
            sec = 0.38
            f = 330 - 60 * np.linspace(0, 1, s.n(sec)) + 14 * np.sin(2 * np.pi * 7 * s.t(sec))
            s.put(x, voice(s, sec, f, ((520, 180), (1150, 260), (2600, 500)), 0.7) * s.env(sec, 0.05, 0.12), 0.1 + i * 0.5)
        return s.room(x, 1.3, 0.8, 2500)
    d = 1.3
    f = 210 + 90 * np.sin(np.pi * np.linspace(0, 1, s.n(d)) ** 0.7)
    return s.room(voice(s, d, f, ((640, 200), (1080, 220), (2500, 500)), 0.35) * s.env(d, 0.08, 0.6), 1.8, 1.0, 2200)


@sound("Creatures", "loud", 4)
def vent_knock(s, v):
    """In the ducts, on its way to you."""
    x = s.silence(0.9)
    if v % 2:
        s.put(x, scrape(s, 0.6, 700, 4500, 45, 540) * s.env(0.6, 0.05, 0.25), 0, 0.8)
    else:
        s.put(x, s.modal(0.7, s.rng.uniform(120, 190), PLATE, 0.22) + thud(s, 0.4, 80), 0)
        s.put(x, s.modal(0.5, 240, PLATE, 0.1), 0.17, 0.5)
    return s.room(x, 1.3, 0.8, 2000)


@sound("Creatures", "loud", 1)
def vent_exit(s, v):
    x = s.silence(1.8)
    s.put(x, s.modal(1.0, 150, PLATE, 0.3) + thud(s, 0.5, 70) * 1.5, 0)
    s.put(x, s.modal(1.2, 330, METAL, 0.3), 0.32, 0.8)
    for i in range(4):
        s.put(x, s.modal(0.5, 420 + 60 * i, METAL, 0.12), 0.5 + 0.13 * i, 0.4 / (i + 1))
    return s.room(x, 1.3, 0.5, 3200)


# ---- La Veilleuse: no throat, only current ------------------------------------------------------

@sound("Creatures", "room", loop=True, rms=-22)
def apex_hum_loop(s, v):
    """A lamp far too bright: mains hum, a filament that sings, slow beats between close tones."""
    d = 9
    body = hum(s, d, 100, [(1, 0.6), (1.006, 0.45), (2, 0.4), (3, 0.22), (4.01, 0.16), (6, 0.08)], 0.002)
    filament = (s.tone(2137, d) + 0.7 * s.tone(2143.5, d) + 0.4 * s.tone(3391, d)) * 0.05 * s.wander(d, 1.5, 0.2, 1)
    return s.loop(body + filament + s.bp(s.noise(d, 0.6), 1800, 6000) * 0.03, 1.0)


@sound("Creatures", "2d", 1)
def apex_surge(s, v):
    """The omens: every lamp around swells, and the room holds its breath. No attack, no end."""
    d = 7.0
    u = np.linspace(0, 1, s.n(d))
    swell = np.sin(np.pi * u ** 1.4) ** 1.5
    x = hum(s, d, 100, [(1, 0.5), (1.01, 0.5), (2, 0.4), (3, 0.25), (5, 0.12)], 0.002)
    x = x * (0.75 + 0.25 * np.sin(2 * np.pi * 0.6 * s.t(d))) + 0.12 * s.tone(1900 + 500 * u ** 2, d) * u
    return s.room(s.sweep_lp(x, 250 + 3500 * swell) * swell, 1.8, 0.5, 2200)


@sound("Creatures", "loud", 2)
def apex_drink(s, v):
    """A lamp drunk to the last drop: the hum climbs, thins out, and the filament ticks as it cools."""
    x = s.silence(2.8)
    d = 1.5
    u = np.linspace(0, 1, s.n(d))
    s.put(x, s.lp(s.tone(100 + (520 + 90 * v) * u ** 2.5, d, "saw"), 2600) * np.sin(np.pi * u ** 2) ** 0.8, 0, 0.7)
    s.put(x, s.modal(0.5, 2350 + 200 * v, GLASS, 0.05), 1.42, 0.5)
    at = 1.6
    for i in range(6):
        s.put(x, click(s, 2500, 8000, 2), at, 0.35 / (1 + 0.4 * i))
        at += 0.08 * 1.45 ** i * s.rng.uniform(0.8, 1.2)
    return s.room(x, 0.9, 0.3, 3000)


@sound("Creatures", "loud", 1)
def apex_reach(s, v):
    """Her hand coming up: the hum tightens for as long as the gesture lasts."""
    d = 0.8
    u = np.linspace(0, 1, s.n(d))
    x = s.tone(100 + 140 * u ** 2, d, "saw") * u ** 1.5 + s.bp(s.white(d), 3000, 9000) * u ** 4 * 0.35
    return s.room(s.sweep_lp(x, 300 + 5000 * u ** 2) * np.minimum(1, (d - s.t(d)) / 0.04), 0.5, 0.25, 3000)


@sound("Creatures", "2d", 1)
def apex_touch(s, v):
    """The current goes through you, then the ears ring."""
    x = s.silence(3.2)
    d = 0.55
    grip = np.clip(s.lp(s.white(d), 60) * 16, 0, 2.5)
    zap = s.drive(s.tone(100, d, "square") * 0.6 + s.bp(s.white(d), 800, 7000) * grip * 1.5, 2.5) * s.env(d, 0.002, 0.25)
    s.put(x, zap, 0)
    s.put(x, thud(s, 0.6, 58, 0.5, 0.18), 0, 1.4)
    s.put(x, s.tone(3150, 2.6) * s.env(2.6, 0.15, 0.7), 0.4, 0.16)
    return s.lp(s.room(x, 1.0, 0.35, 2000), 6500)


# ---- nests -------------------------------------------------------------------------------------

@sound("Nests", "room", 3)
def nest_pulse(s, v):
    """A slow wet heart behind the wall. How far it carries is a setting (Voice Distances)."""
    x = s.silence(1.5)
    s.put(x, thud(s, 0.6, 52, 0.55, 0.13) + s.lp(s.noise(0.6, 1.5), 300) * s.env(0.6, 0.02, 0.1) * 0.5, 0)
    s.put(x, thud(s, 0.6, 44, 0.55, 0.12), 0.34, 0.75)
    return x + wet(s, 1.5, 12, 160, 480) * 0.18


@sound("Nests", "room", 3)
def nest_wet(s, v):
    d = 1.2
    return (wet(s, d, 26 + 6 * v, 180, 900) + s.bp(s.noise(d, 1), 200, 900) * s.wander(d, 12, 0, 1) ** 3 * 0.8) * np.sin(np.pi * np.linspace(0, 1, s.n(d))) ** 0.6


@sound("Nests", "loud", 2)
def nest_hurt(s, v):
    d = 0.8
    x = voice(s, d, 420 - 200 * np.linspace(0, 1, s.n(d)), ((900, 400), (1900, 700), (3300, 900)), 1.4, 0.9) * s.env(d, 0.01, 0.22)
    return s.room(x + wet(s, d, 20, 300, 1200) * 0.25, 0.7, 0.3, 3000)


@sound("Nests", "far", 1)
def nest_death(s, v):
    d = 3.2
    u = np.linspace(0, 1, s.n(d))
    x = voice(s, d, 520 - 430 * u ** 0.6, ((700, 400), (1600, 700), (3000, 1000)), 1.8, 1.0) * (1 - u) ** 1.2 * np.minimum(1, u / 0.02)
    x += wet(s, d, 90, 120, 700) * 0.35 * (1 - u) + s.bp(s.noise(d, 0.3), 1500, 6000) * 0.12 * (1 - u) ** 2
    return s.room(x, 1.6, 0.5, 2600)


@sound("Nests", "loud", 1)
def nest_spawn(s, v):
    """Something tears its way out."""
    d = 1.6
    tear = scrape(s, d, 250, 3200, 60) * np.sin(np.pi * np.linspace(0, 1, s.n(d))) ** 0.6
    x = tear * 0.5 + wet(s, d, 60, 180, 1000) * 0.6
    return s.room(s.put(x, thud(s, 0.4, 70), 1.15, 1.5), 0.9, 0.35, 3000)


@sound("Nests", "far", 1)
def nest_spread(s, v):
    """Elsewhere in the ship, something has taken root."""
    d = 3.0
    x = s.lp(voice(s, d, 55 + 20 * np.sin(np.pi * np.linspace(0, 1, s.n(d))), THROAT, 1.2, 0.7), 700) * np.sin(np.pi * np.linspace(0, 1, s.n(d))) ** 1.5
    return s.lp(s.room(x, 3.0, 2.0, 700), 900)


# ---- organic growth ----------------------------------------------------------------------------

@sound("Growth", "room", loop=True, rms=-27)
def growth_creep_loop(s, v):
    """Fibres stretching in the walls."""
    d = 12
    x = s.loop(s.bp(s.noise(d + 1, 1.2), 90, 500) * s.wander(d + 1, 1.5, 0, 1) ** 2 * 0.5, 1)
    for _ in range(70):
        sec = s.rng.uniform(0.05, 0.3)
        f = s.rng.uniform(140, 520) * np.linspace(1, s.rng.uniform(1.1, 1.8), s.n(sec))
        s.put_wrapped(x, s.lp(s.tone(f, sec, "saw") * (s.white(sec) * 0.5 + 0.7), 1400) * np.sin(np.pi * np.linspace(0, 1, s.n(sec))), s.rng.uniform(0, 12), s.rng.uniform(0.05, 0.4))
    for _ in range(18):
        s.put_wrapped(x, wet(s, 0.3, 4, 200, 700), s.rng.uniform(0, 12), 0.35)
    return x


@sound("Growth", "loud", loop=True, rms=-23)
def growth_heart_loop(s, v):
    x = s.silence(5.2)
    for i in range(3):
        at = i * 5.2 / 3
        s.put_wrapped(x, thud(s, 0.8, 46, 0.5, 0.2) + s.lp(s.noise(0.8, 1.5), 240) * s.env(0.8, 0.03, 0.14) * 0.6, at)
        s.put_wrapped(x, thud(s, 0.7, 38, 0.5, 0.17), at + 0.42, 0.8)
        s.put_wrapped(x, wet(s, 0.9, 16, 140, 520), at + 0.15, 0.3)
    return x


@sound("Growth", "room", 2)
def growth_cleared(s, v):
    d = 0.9
    return s.room(scrape(s, d, 300, 3600, 70) * s.env(d, 0.01, 0.25) * 0.6 + wet(s, d, 22, 250, 1000) * 0.6, 0.5, 0.2, 3000)


@sound("Growth", "room", 1)
def growth_regrow(s, v):
    d = 2.6
    return scrape(s, d, 180, 1500, 22) * np.linspace(0, 1, s.n(d)) ** 0.6 * np.minimum(1, (d - s.t(d)) / 0.3) * 0.5 + wet(s, d, 60, 150, 600) * 0.5


@sound("Growth", "far", 1)
def growth_heart_death(s, v):
    d = 3.6
    x = s.silence(d)
    for i in range(6):
        s.put(x, thud(s, 0.7, 48 - 3 * i, 0.5, 0.18), 0.3 * i ** 1.35, 1.3 - 0.18 * i)
    u = np.linspace(0, 1, len(x))
    x += voice(s, d, 95 - 60 * u, THROAT, 1.8, 0.8) * (1 - u) * np.minimum(1, u / 0.05) + wet(s, d, 90, 120, 600) * 0.4 * (1 - u)
    return s.room(x, 2.0, 0.6, 1800)


@sound("Growth", "far", 1)
def growth_breach(s, v):
    """A panel gives way: a new way through, for you and for them."""
    x = s.silence(2.4)
    s.put(x, scrape(s, 1.0, 200, 2500, 50, 240) * np.linspace(0, 1, s.n(1.0)), 0, 0.6)
    s.put(x, s.modal(1.3, 105, PLATE, 0.5) * 1.3 + thud(s, 0.7, 60) * 1.8, 1.0)
    s.put(x, s.modal(0.9, 230, PLATE, 0.25), 1.32, 0.6)
    s.put(x, s.modal(0.6, 260, PLATE, 0.2), 1.5, 0.35)
    return s.room(x, 1.6, 0.55, 2600)


@sound("Growth", "room", 1)
def torch_start(s, v):
    x = s.silence(0.7)
    for i in range(2):
        s.put(x, click(s, 2000, 8000, 3), 0.02 + 0.11 * i)
    s.put(x, whoosh(s, 0.5, 200, 4500, 0.25) * 1.4 + thud(s, 0.4, 90) * 0.5, 0.16)
    return x


@sound("Growth", "room", loop=True, rms=-22)
def torch_loop(s, v):
    d = 5
    roar = s.bp(s.noise(d, 0.7), 180, 5200) * (1 + 0.35 * s.lp(s.white(d), 30) * 8)
    return s.loop(roar + s.hp(s.noise(d, 0.2), 3500) * 0.35 + s.lp(s.noise(d, 2), 150) * 0.5, 0.8)


@sound("Growth", "close", 1)
def torch_stop(s, v):
    return whoosh(s, 0.35, 150, 2600, 0.1)


@sound("Growth", "close", 1)
def torch_empty(s, v):
    x = s.silence(0.8)
    s.put(x, s.bp(s.noise(0.4, 0.2), 2500, 8000) * s.env(0.4, 0.01, 0.1), 0, 0.5)
    for i in range(3):
        s.put(x, click(s, 2000, 8000, 3), 0.3 + 0.13 * i)
    return x


# ---- gravity and weather -----------------------------------------------------------------------

@sound("Gravity", "far", 1)
def gravity_warning(s, v):
    d = 2.2
    u = np.linspace(0, 1, s.n(d))
    wob = 1 + 0.12 * np.sin(2 * np.pi * np.cumsum(3 + 9 * u) / s.sr)
    x = s.tone(85 * wob, d, "saw") * u ** 0.7 * np.minimum(1, (1 - u) / 0.05)
    for i in range(3):
        s.put(x, beep(s, 620, 0.18, "square"), 0.2 + 0.6 * i, 0.35)
    return s.room(s.lp(x, 1800), 1.2, 0.4, 2500)


@sound("Gravity", "far", 1)
def gravity_lost(s, v):
    """The floor lets go: the hum sinks and leaves a hole."""
    d = 3.2
    u = np.linspace(0, 1, s.n(d))
    x = s.tone(140 * (1 - u) ** 1.6 + 22, d, "saw") * (1 - u) ** 0.8 * np.minimum(1, u / 0.02)
    x += s.bp(s.noise(d, 1), 200, 1500) * u * (1 - u) * 1.2
    return s.room(s.lp(x, 900), 2.2, 0.8, 1200)


@sound("Gravity", "far", 1)
def gravity_restored(s, v):
    """It comes back all at once, with everything that was floating."""
    x = s.silence(2.6)
    s.put(x, s.tone(np.linspace(30, 120, s.n(0.6)), 0.6, "saw") * np.linspace(0, 1, s.n(0.6)), 0, 0.5)
    s.put(x, thud(s, 1.2, 60, 0.5, 0.35) * 2.2, 0.6)
    for _ in range(13):
        s.put(x, s.modal(0.5, s.rng.uniform(180, 900), PLATE, 0.12), 0.63 + s.rng.exponential(0.22), s.rng.uniform(0.15, 0.6))
    return s.room(x, 1.6, 0.5, 2600)


@sound("Gravity", "room", 3)
def gravity_impact(s, v):
    return s.room(s.lp(thud(s, 0.5, 85, 0.5, 0.1) * 1.4 + s.modal(0.5, 170 + 25 * v, PLATE, 0.14), 2500), 0.6, 0.3, 2000)


@sound("Gravity", "loud", loop=True, rms=-29)
def gravity_void_loop(s, v):
    """Inside a weightless area: a held note, almost a pressure."""
    d = 13
    return s.loop(s.tone(55, d) + s.tone(55.7, d) + 0.35 * s.tone(164, d) * s.wander(d, 0.5, 0, 1) + s.bp(s.noise(d, 1), 300, 900) * 0.15, 1.5)


@sound("Weather", "2d", 2)
def weather_strike(s, v):
    """Lightning on Saturn cannot be heard: this is the hull taking the charge."""
    d = 3.5
    x = s.lp(s.noise(d, 2), 140) * s.env(d, 0.01, 0.8) * 1.6
    s.put(x, s.modal(2.2, 64 + 9 * v, PLATE, 0.9), 0.05, 0.9)
    s.put(x, s.bp(s.white(0.25), 1500, 7000) * s.env(0.25, 0.001, 0.05), 0, 0.12)
    return s.room(x, 2.4, 0.8, 800)


@sound("Weather", "room", 3)
def static_glitch(s, v):
    x = s.silence(0.7)
    at = 0.0
    while at < 0.6:
        sec = s.rng.uniform(0.01, 0.09)
        f = s.rng.uniform(300, 2400)
        part = s.bp(s.white(sec), 600, 6500) if s.rng.random() < 0.6 else s.tone(f, sec, "square") * 0.6
        s.put(x, part, at, s.rng.uniform(0.3, 1))
        at += sec + s.rng.exponential(0.03)
    return x


@sound("Weather", "close", loop=True, rms=-30)
def static_loop(s, v):
    d = 6
    x = s.loop(s.bp(s.white(d), 900, 7000) * (0.6 + 0.4 * s.wander(d, 3, 0, 1)), 0.6)
    for _ in range(35):
        s.put_wrapped(x, click(s, 1500, 9000, 2), s.rng.uniform(0, 5.4), s.rng.uniform(0.5, 2.5))
    return x


@sound("Weather", "2d", 1)
def weather_alert(s, v):
    x = s.silence(1.8)
    for i, f in enumerate((523, 440, 523)):
        s.put(x, beep(s, f, 0.42) + 0.3 * beep(s, f * 2, 0.42), i * 0.45)
    return s.room(speaker(s, x), 1.4, 0.35, 2600)


# ---- metro -------------------------------------------------------------------------------------

@sound("Metro", "far", loop=True, rms=-20)
def train_loop(s, v):
    """Rolling: pitch and volume follow the real speed of the train."""
    d = 9
    motor = hum(s, d, 92, [(1, 0.7), (2, 0.5), (3, 0.35), (4.02, 0.2), (6.1, 0.12)], 0.003)
    x = s.loop(motor * 0.6 + s.bp(s.noise(d, 1.5), 40, 900) * 1.1 + s.bp(s.noise(d, 0.5), 1800, 4200) * 0.12, 1)
    for i in range(8):
        for off in (0, 0.13):
            s.put_wrapped(x, thud(s, 0.25, 110, 0.6, 0.04) + 0.4 * s.modal(0.25, 340, PLATE, 0.05), i * 1.0 + off, 0.9)
    return x


@sound("Metro", "loud", 1)
def train_arrive(s, v):
    x = s.silence(3.0)
    u = np.linspace(1, 0, s.n(1.3))
    s.put(x, s.lp(s.tone(300 + 600 * u, 1.3, "saw"), 2200) * u ** 0.5, 0, 0.25)
    s.put(x, s.bp(s.noise(1.1, 0.3), 1200, 7000) * s.env(1.1, 0.03, 0.35), 1.25, 0.8)
    s.put(x, s.modal(0.5, 210, PLATE, 0.1) + thud(s, 0.4, 80), 2.2)
    return s.room(x, 1.4, 0.4, 3000)


@sound("Metro", "far", 1)
def train_emergency(s, v):
    d = 3.0
    u = np.linspace(0, 1, s.n(d))
    base = 2100 - 700 * u + 60 * s.wander(d, 20, -1, 1)
    x = (s.tone(base, d, "saw") + 0.7 * s.tone(base * 1.34, d, "saw") + 0.8 * s.bp(s.white(d), 1500, 5000)) * (1 - u) ** 0.5 * np.minimum(1, u / 0.03)
    s.put(x, thud(s, 0.6, 60) * 3 + s.modal(0.6, 120, PLATE, 0.3) * 2, 2.35)
    return s.room(x, 2.2, 0.6, 3000)


@sound("Metro", "loud", 1)
def train_breakdown(s, v):
    x = s.silence(3.4)
    n = s.n(2.4)
    s.put(x, s.lp(s.tone(np.linspace(240, 25, n), 2.4, "saw"), 1500) * np.linspace(1, 0, n) ** 0.6, 0.1)
    for _ in range(9):
        s.put(x, click(s, 1500, 9000, 8), s.rng.uniform(0, 1.6), s.rng.uniform(0.4, 1.3))
    s.put(x, s.modal(0.8, 95, PLATE, 0.3), 2.5, 0.8)
    return s.room(x, 1.5, 0.45, 2600)


@sound("Metro", "loud", 1)
def train_start(s, v):
    d = 2.6
    u = np.linspace(0, 1, s.n(d))
    x = s.lp(s.tone(40 + 210 * u ** 1.4, d, "saw"), 1600) * np.sin(np.pi * u) ** 0.5
    return s.room(s.put(x, s.modal(0.4, 230, PLATE, 0.1) + thud(s, 0.4, 85), 0.02), 1.2, 0.35, 2600)


@sound("Metro", "loud", 1)
def metro_chime(s, v):
    """Four notes of a line that still believes it is on time."""
    x = s.silence(2.4)
    for i, f in enumerate((587.3, 740, 880, 659.3)):
        s.put(x, s.modal(1.2, f, (1, 2, 3.01, 4.2), 0.5), 0.24 * i)
    return s.room(speaker(s, x), 1.8, 0.5, 3000)


@sound("Metro", "loud", 1)
def station_restored(s, v):
    x = s.silence(3.4)
    for i in range(4):
        s.put(x, s.modal(0.5, 150 + 8 * i, PLATE, 0.12) + thud(s, 0.3, 90) + click(s), 0.05 + 0.45 * i, 0.9)
    n = s.n(2.4)
    s.put(x, s.lp(s.tone(np.linspace(30, 100, n), 2.4, "saw"), 700) * np.linspace(0, 1, n) ** 0.7 * np.minimum(1, np.linspace(6, 0, n)), 0.8, 0.7)
    return s.room(x, 2.0, 0.6, 2400)


@sound("Machines", "room", loop=True, rms=-23)
def repair_loop(s, v):
    x = s.loop(s.bp(s.noise(5, 0.4), 1500, 5000) * 0.06, 1)
    at = 0.0
    while at < 3.8:
        for i in range(4):
            s.put_wrapped(x, click(s, 1800, 6500, 4) + 0.4 * s.modal(0.1, 900, METAL, 0.02), at + i * 0.06)
        at += s.rng.uniform(0.38, 0.6)
    return x


@sound("Machines", "room", 1)
def repair_done(s, v):
    x = s.silence(1.5)
    s.put(x, s.modal(0.5, 240, PLATE, 0.1) + thud(s, 0.3, 95), 0)
    n = s.n(1.0)
    s.put(x, s.lp(s.tone(np.linspace(60, 180, n), 1.0, "saw"), 1200) * np.sin(np.pi * np.linspace(0, 1, n)), 0.2, 0.5)
    return s.put(x, beep(s, 880, 0.16), 1.1, 0.4)


# ---- doors, elevators, passages ----------------------------------------------------------------

def servo_door(s, d, up, seal):
    n = s.n(d)
    f = np.linspace(160, 260, n) if up else np.linspace(250, 150, n)
    x = s.silence(d + 0.6)
    s.put(x, s.lp(s.tone(f, d, "saw"), 1500) * np.sin(np.pi * np.linspace(0, 1, n)) ** 0.4, 0.06, 0.28)
    s.put(x, s.bp(s.noise(d, 0.4), 900, 6000) * s.env(d, 0.02, 0.14), 0.02, 0.6)
    s.put(x, s.modal(0.45, 145, PLATE, 0.12) + thud(s, 0.4, 82), d + 0.04, seal)
    return s.room(x, 0.7, 0.25, 3200)


@sound("Doors", "room", 1)
def door_open(s, v):
    return servo_door(s, 0.6, True, 0.6)


@sound("Doors", "room", 1)
def door_close(s, v):
    return servo_door(s, 0.55, False, 1.1)


@sound("Doors", "room", 1)
def door_denied(s, v):
    x = s.silence(0.6)
    s.put(x, s.modal(0.3, 170, PLATE, 0.07) + thud(s, 0.2, 95), 0)
    for i in range(2):
        s.put(x, beep(s, 196, 0.13, "square"), 0.14 + 0.19 * i, 0.35)
    return x


@sound("Doors", "room", loop=True, rms=-26)
def elevator_loop(s, v):
    d = 8
    return s.loop(hum(s, d, 63, [(1, 0.7), (2, 0.4), (3, 0.25), (5.03, 0.1)], 0.005) + s.bp(s.noise(d, 1), 150, 1400) * 0.4
                  + s.tone(505, d) * 0.03 * s.wander(d, 2, 0.4, 1), 0.8)


@sound("Doors", "room", 1)
def elevator_arrive(s, v):
    return s.room(s.modal(1.6, 1046, (1, 2.0, 3.02, 4.9), 0.6) + s.put(s.silence(1.6), s.modal(1.2, 784, (1, 2, 3.02), 0.5), 0.28), 1.0, 0.25, 4000)


@sound("Doors", "close", 1)
def button_press(s, v):
    x = s.silence(0.16)
    s.put(x, click(s, 900, 4500, 4) + thud(s, 0.05, 260, 0.7, 0.01) * 0.5, 0)
    return s.put(x, click(s, 1500, 6000, 3), 0.07, 0.5)


@sound("Doors", "loud", 1)
def elevator_stuck(s, v):
    x = s.silence(2.6)
    s.put(x, scrape(s, 0.7, 500, 5000, 60, 620) * s.env(0.7, 0.01, 0.25), 0)
    s.put(x, thud(s, 0.8, 62, 0.5, 0.2) * 2 + s.modal(1.2, 110, PLATE, 0.5) * 1.2, 0.35)
    s.put(x, s.lp(s.tone(70 * (1 + 0.1 * s.wander(1.4, 4, -1, 1)), 1.4, "saw"), 600) * s.env(1.4, 0.3, 0.4), 1.0, 0.4)
    return s.room(x, 1.4, 0.5, 2600)


@sound("Doors", "room", 1)
def hatch_open(s, v):
    x = s.silence(1.1)
    s.put(x, scrape(s, 0.6, 600, 4200, 40, 480) * s.env(0.6, 0.05, 0.25), 0.05, 0.5)
    s.put(x, s.modal(0.7, 310, PLATE, 0.2), 0.62)
    return s.room(x, 0.7, 0.3, 3200)


@sound("Doors", "room", 1)
def hatch_close(s, v):
    x = s.silence(0.8)
    s.put(x, s.modal(0.7, 260, PLATE, 0.22) + thud(s, 0.3, 100), 0.03)
    return s.room(s.put(x, click(s, 1200, 5000, 5), 0.2), 0.7, 0.3, 3000)


@sound("Doors", "loud", 1)
def hatch_kick(s, v):
    x = s.silence(1.5)
    s.put(x, thud(s, 0.5, 85) * 2 + s.modal(0.9, 190, PLATE, 0.3), 0)
    s.put(x, s.modal(0.8, 350, METAL, 0.22), 0.36, 0.8)
    s.put(x, s.modal(0.5, 420, METAL, 0.12), 0.56, 0.4)
    return s.room(x, 1.1, 0.45, 3200)


@sound("Doors", "loud", loop=True, rms=-20)
def bulkhead_warning_loop(s, v):
    x = s.silence(2.4)
    for i in range(2):
        s.put_wrapped(x, s.lp(s.tone(311 if i == 0 else 247, 0.9, "square"), 1600) * np.minimum(1, np.minimum(s.t(0.9), 0.9 - s.t(0.9)) / 0.02), i * 1.2)
    return speaker(s, x + s.white(2.4) * 1e-4)


@sound("Doors", "loud", loop=True, rms=-20)
def bulkhead_move_loop(s, v):
    d = 6
    x = hum(s, d, 55, [(1, 0.7), (2, 0.5), (3, 0.4), (5, 0.2), (8, 0.1)], 0.01) + s.lp(s.noise(d, 1.6), 300)
    return s.loop(x + scrape(s, d, 200, 1600, 18, 150) * 0.35, 0.8)


@sound("Doors", "far", 1)
def bulkhead_slam(s, v):
    x = thud(s, 1.8, 52, 0.5, 0.35) * 2.2 + s.modal(1.8, 74, PLATE, 0.8) * 1.2
    s.put(x, s.bp(s.noise(0.7, 0.4), 800, 5000) * s.env(0.7, 0.02, 0.16), 0.12, 0.35)
    return s.room(x, 2.6, 0.7, 1800)


@sound("Doors", "loud", loop=True, rms=-22)
def crank_loop(s, v):
    """Loud on purpose: the creatures hear it too."""
    x = s.silence(3.0)
    for i in range(12):
        s.put_wrapped(x, click(s, 900, 5000, 6) + s.modal(0.2, 380, METAL, 0.05), i * 0.25 + s.rng.uniform(0, 0.02), 1.0 if i % 4 else 1.4)
    s.put_wrapped(x, scrape(s, 1.2, 300, 2200, 14, 260) * np.sin(np.pi * np.linspace(0, 1, s.n(1.2))), 0.2, 0.35)
    return s.put_wrapped(x, scrape(s, 1.2, 300, 2200, 14, 230) * np.sin(np.pi * np.linspace(0, 1, s.n(1.2))), 1.7, 0.35)


@sound("Doors", "room", loop=True, rms=-20)
def chute_slide_loop(s, v):
    d = 4
    return s.loop(s.bp(s.noise(d, 0.9), 120, 2600) * (1 + 0.3 * s.wander(d, 8, -1, 1)) + s.reson(s.noise(d, 1), 210, 8), 0.6)


@sound("Doors", "loud", 1)
def chute_landing(s, v):
    x = thud(s, 0.9, 72, 0.5, 0.16) * 1.8
    for _ in range(9):
        s.put(x, s.bp(s.noise(0.15, 0.5), 400, 3500) * s.env(0.15, 0.004, 0.03), s.rng.uniform(0.02, 0.5), s.rng.uniform(0.2, 0.7))
    return s.room(x, 0.8, 0.3, 2400)


# ---- terminals, intercom, machines -------------------------------------------------------------

@sound("Terminals", "close", 1)
def terminal_key(s, v):
    x = s.silence(0.12)
    s.put(x, click(s, 1400, 5500, 4) + thud(s, 0.05, 210, 0.8, 0.012) * 0.6, 0)
    return s.put(x, click(s, 2200, 7000, 2), 0.055, 0.35)


@sound("Terminals", "close", loop=True, rms=-36)
def terminal_hum(s, v):
    d = 7
    return s.loop(hum(s, d, 100, [(1, 0.4), (2, 0.5), (3, 0.2), (4, 0.15)], 0.001) + s.tone(15600, d) * 0.03 + s.bp(s.noise(d, 0.8), 400, 3000) * 0.25, 0.8)


@sound("Terminals", "room", 1)
def terminal_boot(s, v):
    x = s.silence(2.0)
    s.put(x, thud(s, 0.4, 70) * 1.2 + click(s), 0)
    n = s.n(0.8)
    s.put(x, s.tone(np.linspace(300, 9000, n), 0.8) * np.linspace(0.3, 0, n), 0.04, 0.3)
    s.put(x, beep(s, 990, 0.14, "square"), 0.95, 0.3)
    for i in range(7):
        s.put(x, click(s, 500, 2500, 6), 1.15 + 0.09 * i + s.rng.uniform(0, 0.03), 0.4)
    return x


@sound("Terminals", "close", 1)
def terminal_accept(s, v):
    x = s.silence(0.36)
    s.put(x, beep(s, 660, 0.1, "square"), 0, 0.5)
    return s.put(x, beep(s, 990, 0.17, "square"), 0.12, 0.5)


@sound("Terminals", "close", 1)
def terminal_deny(s, v):
    x = s.silence(0.5)
    for i in range(2):
        s.put(x, beep(s, 165, 0.17, "square"), 0.22 * i, 0.6)
    return x


@sound("Terminals", "loud", 1)
def terminal_alarm(s, v):
    x = s.silence(3.0)
    for i in range(10):
        s.put(x, beep(s, 1180 if i % 2 else 880, 0.26, "square"), 0.29 * i, 0.6)
    return s.room(speaker(s, x), 1.0, 0.3, 3000)


@sound("Machines", "loud", loop=True, rms=-20)
def intercom_ring_loop(s, v):
    x = s.silence(3.6)
    for k in range(2):
        for i in range(12):
            s.put(x, s.modal(0.2, 1240 if i % 2 else 1470, (1, 2.76, 5.4), 0.08), 0.02 + 0.75 * k + 0.045 * i)
    return s.lp(x, 6000)


@sound("Machines", "room", 1)
def intercom_pickup(s, v):
    x = s.silence(0.5)
    s.put(x, click(s, 800, 4000, 6), 0)
    return s.put(x, s.bp(s.white(0.3), 600, 3400) * s.env(0.3, 0.005, 0.09), 0.07, 0.5)


@sound("Machines", "room", 1)
def intercom_hangup(s, v):
    x = s.silence(0.45)
    s.put(x, s.bp(s.white(0.12), 600, 3400) * s.env(0.12, 0.002, 0.05), 0, 0.5)
    return s.put(x, click(s, 700, 3500, 8) + thud(s, 0.1, 150, 0.7, 0.02), 0.1)


@sound("Machines", "room", loop=True, rms=-36)
def intercom_line_loop(s, v):
    """A living line: breath and room. A Mimic's call does not have it."""
    d = 9
    breath = np.maximum(0, np.sin(2 * np.pi * np.arange(s.n(8)) / s.sr / 4)) ** 1.5
    x = s.loop(s.bp(s.noise(d, 0.6), 400, 3200), 1)
    return x * 0.5 + s.bp(s.noise(8, 0.5), 700, 2600) * breath * 0.7


@sound("Machines", "room", 1)
def intercom_buzzer(s, v):
    x = s.silence(1.0)
    for i in range(2):
        s.put(x, s.lp(s.tone(118, 0.36, "square"), 2500) * s.env(0.36, 0.005, 2), 0.46 * i, 0.6)
    return speaker(s, x)


@sound("Machines", "room", loop=True, rms=-25)
def servo_loop(s, v):
    d = 5
    return s.loop(s.lp(s.tone(185 * s.wander(d, 3, 0.9, 1.15), d, "saw"), 2400) * 0.6 + s.tone(1480 * s.wander(d, 3, 0.95, 1.05), d) * 0.08 + s.bp(s.noise(d, 0.6), 800, 4000) * 0.12, 0.6)


@sound("Machines", "room", 1)
def machine_grab(s, v):
    x = s.silence(0.5)
    s.put(x, s.bp(s.noise(0.25, 0.3), 1500, 7000) * s.env(0.25, 0.01, 0.06), 0, 0.5)
    return s.put(x, s.modal(0.25, 520, METAL, 0.05) + click(s), 0.14)


@sound("Machines", "room", 1)
def machine_drop(s, v):
    x = s.silence(1.0)
    s.put(x, thud(s, 0.3, 120) + s.modal(0.4, 230, PLATE, 0.1), 0)
    s.put(x, s.modal(0.3, 260, PLATE, 0.07), 0.16, 0.5)
    return s.put(x, s.modal(0.4, 330, PLATE, 0.09), 0.45, 0.7)


@sound("Machines", "room", 1)
def power_down(s, v):
    n = s.n(1.4)
    x = s.lp(s.tone(np.linspace(420, 30, n), 1.4, "saw"), 2200) * np.linspace(1, 0, n) ** 0.7
    return s.put(np.concatenate([x, s.silence(0.3)]), thud(s, 0.3, 100) + click(s), 1.3, 0.6)


@sound("Machines", "room", 1)
def power_up(s, v):
    n = s.n(1.4)
    x = s.lp(s.tone(np.linspace(40, 400, n) ** 1.0, 1.4, "saw"), 2200) * np.sin(np.pi * np.linspace(0, 1, n) ** 1.6) ** 0.6
    s.put(x, click(s) + thud(s, 0.2, 110), 0)
    return s.put(np.concatenate([x, s.silence(0.4)]), beep(s, 740, 0.2), 1.35, 0.3)


@sound("Machines", "loud", 2)
def malfunction(s, v):
    x = s.silence(1.5)
    at = 0.0
    while at < 1.2:
        sec = s.rng.uniform(0.04, 0.2)
        s.put(x, s.lp(s.tone(s.rng.uniform(90, 900), sec, "square"), 3000), at, 0.4)
        s.put(x, click(s, 1500, 9000, 5), at + sec, 0.9)
        at += sec + s.rng.uniform(0, 0.12)
    return s.room(x, 0.6, 0.25, 3500)


@sound("Machines", "room", loop=True, rms=-28)
def scrub_loop(s, v):
    x = s.silence(3.0)
    for i in range(6):
        s.put_wrapped(x, s.bp(s.noise(0.45, 0.4), 900, 5000) * np.sin(np.pi * np.linspace(0, 1, s.n(0.45))), i * 0.5, 1.0 if i % 2 else 0.7)
    return x


# ---- loot, locks, workbench ---------------------------------------------------------------------

@sound("Machines", "room", 2)
def locker_open(s, v):
    x = s.silence(1.0)
    s.put(x, click(s, 900, 4000, 7) + s.modal(0.2, 420, PLATE, 0.04), 0)
    f = np.linspace(360, 520 + 80 * v, s.n(0.5))
    s.put(x, s.lp(s.tone(f, 0.5, "saw") * np.clip(s.white(0.5), 0, 1), 2600) * s.env(0.5, 0.1, 0.2), 0.12, 0.35)
    return s.room(s.put(x, s.modal(0.4, 230, PLATE, 0.12), 0.6, 0.4), 0.4, 0.2, 3000)


@sound("Machines", "room", 1)
def locker_close(s, v):
    return s.room(s.modal(0.6, 215, PLATE, 0.15) + thud(s, 0.6, 105) + s.put(s.silence(0.6), click(s, 900, 4000, 6), 0.05), 0.5, 0.25, 3000)


@sound("Machines", "close", 2)
def rummage(s, v):
    x = s.silence(1.25)
    for _ in range(15):
        at = s.rng.uniform(0, 1.05)
        if s.rng.random() < 0.55:
            s.put(x, s.bp(s.noise(0.18, 0.5), 700, 5500) * s.env(0.18, 0.04, 0.05), at, s.rng.uniform(0.3, 0.9))
        else:
            s.put(x, s.modal(0.15, s.rng.uniform(500, 1500), METAL, 0.03), at, s.rng.uniform(0.15, 0.5))
    return x


@sound("Machines", "room", 1)
def lock_rattle(s, v):
    x = s.silence(0.6)
    for i in range(3):
        s.put(x, s.modal(0.2, 300 + 40 * i, PLATE, 0.05) + click(s, 900, 4000, 5), 0.13 * i, 0.8)
    return x


@sound("Machines", "close", 1)
def item_take(s, v):
    x = s.silence(0.4)
    s.put(x, s.bp(s.noise(0.3, 0.5), 600, 5000) * s.env(0.3, 0.05, 0.07), 0, 0.8)
    return s.put(x, click(s, 1000, 4000, 4), 0.2, 0.5)


@sound("Machines", "room", 1)
def lock_open(s, v):
    x = s.silence(0.8)
    s.put(x, beep(s, 880, 0.09), 0, 0.3)
    s.put(x, s.modal(0.3, 260, PLATE, 0.07) + click(s, 900, 4500, 8), 0.14)
    return s.put(x, s.modal(0.3, 200, PLATE, 0.09) + thud(s, 0.2, 110), 0.36)


@sound("Machines", "loud", 2)
def lock_force(s, v):
    x = s.silence(1.0)
    s.put(x, scrape(s, 0.5, 400, 4500, 50, 430) * s.env(0.5, 0.05, 0.2), 0, 0.7)
    return s.room(s.put(x, s.modal(0.5, 170 + 20 * v, PLATE, 0.18) + thud(s, 0.4, 88), 0.42), 0.9, 0.35, 3000)


@sound("Machines", "room", 1)
def workbench_open(s, v):
    x = s.silence(0.9)
    s.put(x, click(s) + thud(s, 0.2, 120), 0)
    return s.put(x, hum(s, 0.8, 100, [(1, 0.3), (2, 0.4), (4, 0.2)]) * np.minimum(1, np.linspace(4, 0, s.n(0.8))), 0.05, 0.4)


@sound("Machines", "room", 1)
def workbench_work(s, v):
    x = s.silence(2.4)
    whirr = s.lp(s.tone(np.interp(s.t(0.9), (0, 0.15, 0.9), (120, 340, 300)), 0.9, "saw"), 3500)
    s.put(x, whirr * s.env(0.9, 0.05, 2), 0, 0.35)
    for i in range(3):
        s.put(x, s.modal(0.35, 640, METAL, 0.1) + click(s), 1.1 + 0.28 * i, 0.8)
    return s.put(x, s.bp(s.noise(0.5, 0.3), 1500, 7000) * s.env(0.5, 0.02, 0.12), 1.9, 0.5)


@sound("Machines", "room", 1)
def workbench_done(s, v):
    return s.put(s.modal(1.3, 740, (1, 2, 3.0), 0.4), s.modal(1.0, 1108, (1, 2, 3.0), 0.4), 0.16)


@sound("Machines", "room", 1)
def salvage(s, v):
    x = s.silence(1.3)
    for _ in range(9):
        s.put(x, s.modal(0.35, s.rng.uniform(350, 1200), METAL, 0.09), s.rng.uniform(0, 0.8), s.rng.uniform(0.3, 1))
    return s.put(x, scrape(s, 0.5, 700, 5000, 60, 700) * s.env(0.5, 0.03, 0.2), 0, 0.5)


# ---- drone -------------------------------------------------------------------------------------

@sound("Machines", "close", 3)
def drone_step(s, v):
    return s.put(s.silence(0.12), click(s, 2200, 7500, 2) + s.modal(0.08, 1500 + 200 * v, METAL, 0.012) * 0.5, 0)


@sound("Machines", "2d", 1)
def drone_scan(s, v):
    x = s.silence(1.3)
    n = s.n(0.7)
    s.put(x, s.tone(np.linspace(500, 2600, n), 0.7) * np.sin(np.pi * np.linspace(0, 1, n)), 0, 0.4)
    return s.room(s.put(x, beep(s, 1760, 0.1), 0.85, 0.4), 0.6, 0.3, 5000)


@sound("Machines", "2d", 1)
def link_on(s, v):
    x = s.silence(0.7)
    s.put(x, click(s, 900, 4500, 6) + thud(s, 0.1, 160), 0)
    s.put(x, s.bp(s.white(0.4), 800, 6000) * s.env(0.4, 0.01, 0.12), 0.06, 0.3)
    return s.put(x, beep(s, 620, 0.12) + s.put(s.silence(0.12), beep(s, 930, 0.1), 0.02), 0.4, 0.3)


@sound("Machines", "2d", 1)
def link_lost(s, v):
    x = s.silence(0.9)
    s.put(x, s.bp(s.white(0.7), 500, 7000) * s.env(0.7, 0.002, 0.2), 0, 0.7)
    return s.put(x, s.tone(np.linspace(900, 90, s.n(0.4)), 0.4, "square") * s.env(0.4, 0.002, 0.15), 0, 0.3)


# ---- player ------------------------------------------------------------------------------------

STEP = dict(group="Player", attenuation="close", variants=5, peak=-9)


@sound(**STEP)
def step_metal(s, v):
    """Industrial grating: it rings, it gives you away."""
    x = s.silence(0.4)
    s.put(x, thud(s, 0.2, 105, 0.6, 0.035) + s.lp(s.noise(0.2, 0.8), 2500) * s.env(0.2, 0.002, 0.02) * 0.6, 0)
    s.put(x, s.modal(0.35, s.rng.uniform(240, 310), PLATE, 0.09), 0.004, 0.4)
    return s.put(x, click(s, 1200, 4500, 4), s.rng.uniform(0.05, 0.08), 0.3)


@sound(**STEP)
def step_hard(s, v):
    """Crew decks: rubber sole on hard floor."""
    x = s.silence(0.3)
    s.put(x, thud(s, 0.2, 120, 0.6, 0.03) + s.bp(s.noise(0.2, 0.7), 250, 3000) * s.env(0.2, 0.002, 0.018), 0)
    return s.put(x, s.bp(s.noise(0.12, 0.5), 800, 4000) * s.env(0.12, 0.01, 0.02), s.rng.uniform(0.06, 0.09), 0.3)


@sound(**STEP)
def step_carpet(s, v):
    """Passenger decks: almost nothing. You could be followed."""
    x = s.silence(0.3)
    s.put(x, s.lp(thud(s, 0.25, 90, 0.6, 0.04), 300) + s.lp(s.noise(0.25, 1.2), 900) * s.env(0.25, 0.012, 0.035) * 0.6, 0)
    return x


@sound(**STEP)
def step_organic(s, v):
    return s.put(s.lp(s.noise(0.35, 1), 1100) * s.env(0.35, 0.01, 0.05) * 0.6, wet(s, 0.28, 9, 220, 900), 0.03, 0.8)


@sound("Player", "close", 3, peak=-8)
def stomach_growl(s, v):
    """An empty stomach: low bubbles that roll, then settle."""
    d = 1.5 + 0.3 * v
    shape = np.sin(np.pi * np.linspace(0, 1, s.n(d)) ** 0.7) ** 1.5
    roll = s.lp(voice(s, d, 46 + 6 * v + 14 * s.wander(d, 5, -1, 1), ((140, 90), (290, 140), (520, 200)), 0.5, 0.6), 700)
    return roll * shape * (0.6 + 0.4 * s.wander(d, 11, -1, 1)) + wet(s, d, 7, 90, 260) * 0.35


@sound("Player", "room", 2)
def land(s, v):
    x = thud(s, 0.5, 80, 0.5, 0.09) * 1.5 + s.lp(s.noise(0.5, 0.8), 2200) * s.env(0.5, 0.003, 0.05)
    return s.put(x, s.bp(s.noise(0.2, 0.4), 700, 4500) * s.env(0.2, 0.03, 0.05), 0.06, 0.4)


@sound("Player", "room", 1)
def land_hard(s, v):
    x = thud(s, 0.9, 66, 0.5, 0.16) * 2 + s.modal(0.9, 140, PLATE, 0.2) * 0.6 + s.lp(s.noise(0.9, 0.8), 1800) * s.env(0.9, 0.003, 0.08)
    return s.put(x, voice(s, 0.32, 118, ((520, 200), (1100, 300)), 1.2) * s.env(0.32, 0.02, 0.09), 0.07, 0.8)


def effort(s, sec, pitch):
    """A short breath of effort (no recorded voice: a formant noise)."""
    return voice(s, sec, pitch, ((480, 220), (1150, 320), (2500, 600)), 2.2) * np.sin(np.pi * np.linspace(0, 1, s.n(sec)) ** 0.7)


@sound("Player", "room", 1)
def move_mantle(s, v):
    x = s.silence(0.95)
    s.put(x, s.lp(s.noise(0.2, 0.8), 2500) * s.env(0.2, 0.004, 0.03) + thud(s, 0.2, 110), 0)
    s.put(x, effort(s, 0.4, 125), 0.08, 0.35)
    s.put(x, s.bp(s.noise(0.5, 0.5), 500, 4000) * np.sin(np.pi * np.linspace(0, 1, s.n(0.5))) ** 2, 0.2, 0.45)
    return s.put(x, step_hard(s, 0), 0.68, 0.7)


@sound("Player", "room", 1)
def move_vault(s, v):
    x = s.silence(0.7)
    s.put(x, s.modal(0.2, 260, PLATE, 0.05) + thud(s, 0.2, 105), 0)
    s.put(x, whoosh(s, 0.4, 200, 2600), 0.05, 0.5)
    return s.put(x, step_hard(s, 0), 0.45, 0.9)


@sound("Player", "room", 1)
def move_grab(s, v):
    x = s.silence(0.6)
    s.put(x, s.modal(0.4, 210, PLATE, 0.09) + s.bp(s.noise(0.4, 0.5), 400, 4000) * s.env(0.4, 0.002, 0.03), 0)
    return s.put(x, effort(s, 0.32, 135), 0.08, 0.4)


@sound("Player", "room", 1)
def move_slide(s, v):
    d = 1.0
    x = scrape(s, d, 250, 4200, 90) * s.env(d, 0.03, 0.45)
    return s.put(x, thud(s, 0.3, 95), 0, 1.2)


@sound("Player", "room", 1)
def move_roll(s, v):
    x = s.silence(0.9)
    for i, at in enumerate((0, 0.16, 0.34)):
        s.put(x, thud(s, 0.3, 95 - 8 * i, 0.6, 0.06) + s.bp(s.noise(0.3, 0.6), 300, 3000) * s.env(0.3, 0.02, 0.05) * 0.8, at, 1 - 0.2 * i)
    return s.put(x, step_hard(s, 1), 0.6, 0.7)


@sound("Player", "close", 1)
def move_prone(s, v):
    return s.bp(s.noise(0.8, 0.6), 250, 3200) * np.sin(np.pi * np.linspace(0, 1, s.n(0.8))) ** 1.4 * (1 + 0.4 * s.wander(0.8, 12, -1, 1))


@sound("Player", "room", 4, peak=-6)
def ladder_rung(s, v):
    x = s.modal(0.6, 330 + 22 * v, METAL, 0.16) * 0.7 + s.bp(s.noise(0.6, 0.5), 400, 3500) * s.env(0.6, 0.003, 0.03)
    return s.room(x, 0.5, 0.25, 3500)


@sound("Player", "close", 1)
def grip_slip(s, v):
    x = s.silence(0.7)
    for i in range(4):
        s.put(x, scrape(s, 0.12, 900, 5000, 90) * s.env(0.12, 0.01, 0.04), 0.13 * i, 0.5 + 0.2 * i)
    return s.put(x, effort(s, 0.4, 150), 0.2, 0.4)


@sound("Player", "close", 1)
def flashlight_on(s, v):
    return s.put(s.silence(0.14), click(s, 1100, 5200, 5) + thud(s, 0.04, 300, 0.8, 0.008) * 0.4, 0)


@sound("Player", "close", 1)
def flashlight_off(s, v):
    return s.put(s.silence(0.14), click(s, 800, 3600, 5), 0)


@sound("Player", "close", 1)
def flashlight_dying(s, v):
    x = s.silence(0.8)
    for i in range(5):
        s.put(x, s.bp(s.white(0.06), 1500, 7000) * s.env(0.06, 0.001, 0.015), s.rng.uniform(0, 0.6), 0.6)
    return x + s.tone(np.linspace(1900, 900, s.n(0.8)), 0.8) * 0.08 * s.env(0.8, 0.01, 0.3)


@sound("Player", "2d", 1)
def knocked_out(s, v):
    d = 3.0
    u = np.linspace(0, 1, s.n(d))
    x = thud(s, d, 55, 0.5, 0.3) * 1.6 + s.tone(3100, d) * 0.12 * (1 - u) * np.minimum(1, u / 0.05)
    s.put(x, thud(s, 0.3, 50), 1.1, 0.8)
    s.put(x, thud(s, 0.3, 46), 1.45, 0.5)
    return s.lp(x, 4000)


@sound("Player", "2d", 1)
def wake_up(s, v):
    d = 2.2
    u = np.linspace(0, 1, s.n(d))
    x = s.bp(s.noise(d, 0.5), 700, 3500) * np.exp(-((u - 0.25) / 0.12) ** 2) + s.bp(s.noise(d, 0.8), 350, 1800) * np.exp(-((u - 0.6) / 0.15) ** 2)
    return x


def breath_air(s, sec, inward):
    """Air through a mouth, close: brighter coming in than going out."""
    lo, hi = (900, 5200) if inward else (420, 2600)
    return s.bp(s.noise(sec, 0.6), lo, hi) * np.sin(np.pi * np.linspace(0, 1, s.n(sec)) ** (1.4 if inward else 0.6)) ** 1.5


@sound("Player", "close", 3, peak=-14)
def breath_hidden(s, v):
    """Shut in a locker: in, a pause, out."""
    x = s.silence(2.0)
    s.put(x, breath_air(s, 0.7, True), 0.0, 0.7)
    return s.put(x, breath_air(s, 1.0 + 0.1 * v, False), 0.85, 0.9)


@sound("Player", "close", 1, peak=-10)
def breath_held(s, v):
    return s.put(s.silence(0.5), breath_air(s, 0.4, True), 0.0)


@sound("Player", "room", 2, peak=-5)
def breath_gasp(s, v):
    """Out of air: it all comes in at once."""
    x = s.silence(1.5)
    s.put(x, breath_air(s, 0.45, True) + effort(s, 0.45, 210 + 20 * v) * 0.35, 0.0, 1.3)
    s.put(x, breath_air(s, 0.4, False), 0.5, 0.8)
    return s.put(x, breath_air(s, 0.35, True), 0.95, 0.6)


@sound("Player", "close", 2, peak=-8)
def throw_whoosh(s, v):
    return whoosh(s, 0.32 + 0.04 * v, 400, 3600, 0.35)


@sound("Player", "loud", 3)
def can_impact(s, v):
    """An empty can on a metal floor: a clank, two bounces, a short roll."""
    base = (620, 700, 560)[v]
    x = s.silence(1.3)
    for at, gain in ((0.0, 1.0), (0.19 + 0.02 * v, 0.55), (0.32 + 0.02 * v, 0.3)):
        s.put(x, click(s, 1200, 7000, 4) + s.modal(0.5, base * s.rng.uniform(0.97, 1.03), METAL, 0.09), at, gain)
    s.put(x, scrape(s, 0.7, 700, 3800, 18, base) * s.env(0.7, 0.05, 0.25), 0.42, 0.14)
    return s.room(x, 1.1, 0.3, 4200)


@sound("Player", "loud", 2)
def glass_break(s, v):
    x = s.silence(1.4)
    s.put(x, click(s, 2200, 9000, 9), 0.0, 1.2)
    for i in range(16):
        s.put(x, s.modal(0.4, s.rng.uniform(2100, 5200), GLASS, 0.05), abs(s.rng.normal(0, 0.16)), s.rng.uniform(0.1, 0.7))
    return s.room(x, 0.9, 0.25, 6000)


@sound("Player", "room", 3)
def flashlight_crank(s, v):
    """One turn of the handle: a ratchet and a small dynamo that whines."""
    d = 0.8
    x = s.silence(d)
    for i in range(7):
        s.put(x, click(s, 1400, 6500, 3), i * 0.095 + s.rng.uniform(0, 0.012), 0.8)
    u = np.linspace(0, 1, s.n(d))
    whine = s.bp(s.tone(210 + 150 * np.sin(np.pi * u) + 12 * v, d, "saw"), 250, 2600)
    return x + whine * np.sin(np.pi * u) * 0.3


# ---- weapons -----------------------------------------------------------------------------------

@sound("Weapons", "far", 3)
def gun_shot(s, v):
    x = s.white(0.9) * s.env(0.9, 0.0006, 0.022) * 1.6 + s.lp(s.noise(0.9, 1), 1400) * s.env(0.9, 0.001, 0.09) * 0.8 + thud(s, 0.9, 120, 0.4, 0.07) * 1.6
    return s.room(s.drive(x, 1.6), 1.6, 0.6, 2600)


@sound("Weapons", "room", 3)
def melee_swing(s, v):
    return whoosh(s, 0.36, 250, 3200 + 400 * v, 0.55)


@sound("Weapons", "room", 3)
def weapon_hit(s, v):
    x = thud(s, 0.4, 105, 0.5, 0.05) * 1.4 + s.bp(s.noise(0.4, 0.8), 300, 3000) * s.env(0.4, 0.001, 0.03)
    return s.put(x, wet(s, 0.25, 7, 250, 900), 0.02, 0.6)


@sound("Weapons", "close", 1)
def gun_empty(s, v):
    return s.put(s.silence(0.18), click(s, 1200, 5500, 4) + s.modal(0.1, 1100, METAL, 0.012) * 0.4, 0)


@sound("Weapons", "room", 1)
def gun_reload(s, v):
    x = s.silence(1.5)
    s.put(x, click(s, 900, 4500, 6) + s.modal(0.15, 700, METAL, 0.03), 0.02)
    s.put(x, scrape(s, 0.25, 900, 5000, 60) * s.env(0.25, 0.05, 0.08), 0.1, 0.5)
    s.put(x, click(s, 700, 4000, 8) + thud(s, 0.1, 170, 0.7, 0.02), 0.75, 1.1)
    s.put(x, scrape(s, 0.15, 900, 6000, 80), 1.05, 0.4)
    return s.put(x, click(s, 1000, 5500, 6) + s.modal(0.15, 850, METAL, 0.03), 1.22, 1.1)


@sound("Weapons", "room", 1)
def gun_jam(s, v):
    x = s.silence(0.6)
    s.put(x, scrape(s, 0.18, 700, 5000, 70, 900), 0, 0.6)
    return s.put(x, s.modal(0.3, 480, METAL, 0.06) + click(s, 900, 4000, 7), 0.14)


@sound("Weapons", "room", 1)
def weapon_break(s, v):
    x = s.modal(0.9, 380, METAL, 0.2) + s.white(0.9) * s.env(0.9, 0.0005, 0.02)
    for i in range(4):
        s.put(x, s.modal(0.3, 900 + 200 * i, METAL, 0.06), 0.2 + 0.11 * i, 0.5 / (1 + i))
    return s.room(x, 0.5, 0.25, 4000)


# ---- alerts ------------------------------------------------------------------------------------

def klaxon(s, d, notes, on):
    x = s.silence(d)
    for at, f in notes:
        t = s.t(on)
        s.put_wrapped(x, (s.tone(f, on, "saw") + 0.6 * s.tone(f * 1.006, on, "square")) * np.minimum(1, np.minimum(t / 0.03, (on - t) / 0.05)), at)
    return speaker(s, x + s.white(d) * 1e-4)


@sound("Alerts", "loud", loop=True, rms=-25)
def klaxon_minor_loop(s, v):
    return klaxon(s, 3.0, ((0, 440), (0.35, 440)), 0.22)


@sound("Alerts", "far", loop=True, rms=-21)
def klaxon_major_loop(s, v):
    return klaxon(s, 2.4, ((0, 370), (0.6, 294), (1.2, 370), (1.8, 294)), 0.5)


@sound("Alerts", "far", loop=True, rms=-19)
def klaxon_critical_loop(s, v):
    d = 1.6
    f = 330 + 260 * (np.arange(s.n(d)) / s.sr % 0.8) / 0.8
    x = s.tone(f, d, "saw", 0.0) * np.minimum(1, (np.arange(s.n(d)) / s.sr % 0.8) / 0.01) * np.minimum(1, (0.8 - np.arange(s.n(d)) / s.sr % 0.8) / 0.03)
    return speaker(s, x)


@sound("Alerts", "2d", 1)
def incident_start(s, v):
    """Something broke somewhere: heard through the structure, not announced by a jingle."""
    x = s.silence(2.6)
    s.put(x, s.lp(thud(s, 1.2, 48, 0.5, 0.4) * 1.8 + s.modal(1.6, 70, PLATE, 0.6), 700), 0)
    for i in range(2):
        s.put(x, speaker(s, beep(s, 392, 0.24, "square")), 1.0 + 0.36 * i, 0.16)
    return s.room(x, 2.0, 0.6, 1400)


@sound("Alerts", "2d", 1)
def incident_worse(s, v):
    x = s.silence(3.0)
    s.put(x, scare_hull_groan(s, 0)[:s.n(2.8)], 0, 0.6)
    return s.put(x, s.lp(thud(s, 1.2, 42, 0.5, 0.4), 400), 0.8, 1.4)


@sound("Alerts", "2d", 1)
def blackout(s, v):
    """The current goes: relays drop one by one, then the hum dies."""
    x = s.silence(3.0)
    for i in range(5):
        s.put(x, s.modal(0.6, 120 + 10 * i, PLATE, 0.16) + thud(s, 0.4, 75) * 1.2, 0.02 + 0.24 * i, 1 - 0.15 * i)
    n = s.n(2.2)
    s.put(x, s.lp(s.tone(np.linspace(100, 18, n), 2.2, "saw"), 700) * np.linspace(1, 0, n), 0.1, 0.7)
    return s.room(x, 2.2, 0.7, 1500)


@sound("Alerts", "2d", 1)
def power_back(s, v):
    return station_restored(s, 0)


@sound("Alerts", "2d", 1)
def incident_solved(s, v):
    x = s.silence(1.8)
    s.put(x, s.modal(1.4, 392, (1, 2, 3), 0.5) * 0.7, 0)
    s.put(x, s.modal(1.4, 587, (1, 2, 3), 0.5) * 0.6, 0.18)
    return s.lp(s.room(x, 1.5, 0.5, 2000), 2500)


@sound("Alerts", "2d", 1)
def clue(s, v):
    return s.lp(s.room(s.modal(1.8, 311, (1, 2.01, 2.99), 0.7) + s.put(s.silence(1.8), s.modal(1.5, 466, (1, 2, 3), 0.6), 0.22, 0.7), 1.6, 0.6, 1800), 2200)


@sound("Alerts", "far", 1)
def sabotage_act(s, v):
    x = s.silence(2.0)
    for _ in range(12):
        s.put(x, click(s, 1200, 9000, 8), s.rng.exponential(0.25), s.rng.uniform(0.5, 1.4))
    s.put(x, thud(s, 1.0, 62, 0.5, 0.25) * 2 + s.bp(s.noise(1.0, 0.8), 200, 3000) * s.env(1.0, 0.002, 0.12), 0)
    return s.room(x, 2.0, 0.8, 1600)
