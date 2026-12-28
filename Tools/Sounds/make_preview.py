#!/usr/bin/env python3
"""Short mixes of the placeholder sounds, to judge them without Unreal: python3 Tools/Sounds/make_preview.py <folder>

One stereo .wav per scene: what a player would hear walking there. Levels follow the sound table of the
game by eye; no reverb and no occlusion, which Unreal adds.
"""
import json
import os
import sys
import wave

import numpy as np

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SOURCE = os.path.join(ROOT, "SourceArt", "Audio", "Placeholder")
RATE = 32000


def load(manifest, name, variation=0):
    files = manifest[name]["files"]
    path = os.path.join(SOURCE, manifest[name]["group"], files[variation % len(files)]["name"] + ".wav")
    with wave.open(path, "rb") as f:
        return np.frombuffer(f.readframes(f.getnframes()), "<i2") / 32768.0


class Mix(object):
    def __init__(self, manifest, seconds):
        self.manifest = manifest
        self.out = np.zeros((int(seconds * RATE), 2))

    def add(self, name, at, volume=1.0, pan=0.0, variation=0):
        """pan: -1 left, 1 right."""
        x = load(self.manifest, name, variation)
        start = int(at * RATE)
        x = x[:max(0, len(self.out) - start)] * volume
        angle = (pan + 1) * np.pi / 4
        self.out[start:start + len(x)] += np.outer(x, (np.cos(angle), np.sin(angle)))
        return self

    def bed(self, name, volume=1.0, start=0.0, end=None, fade=1.5):
        """A loop held from start to end."""
        x = load(self.manifest, name)
        first, last = int(start * RATE), int(end * RATE) if end else len(self.out)
        held = np.tile(x, (last - first) // len(x) + 1)[:last - first] * volume
        n = min(int(fade * RATE), len(held) // 2)
        held[:n] *= np.linspace(0, 1, n)
        held[-n:] *= np.linspace(1, 0, n)
        self.out[first:last] += held[:, None] * 0.707
        return self

    def steps(self, name, start, end, every=0.55, volume=0.4):
        for i, at in enumerate(np.arange(start, end, every)):
            self.add(name, at, volume, 0.1 if i % 2 else -0.1, i * 3 % 5)
        return self


def scenes(m):
    yield "1-passagers", Mix(m, 30).bed("bed_passenger", 3.0).steps("step_carpet", 2, 12) \
        .add("scare_chair_drag", 9, 0.25, 0.7).add("scare_music_box", 14, 0.22, -0.6) \
        .bed("layer_dread", 1.5, 15, 30).add("scare_whisper", 22, 0.2, 0.8).add("scare_glass", 26, 0.3, -0.8)
    yield "2-equipage", Mix(m, 30).bed("bed_crew", 2.5).steps("step_metal", 2, 11).add("scare_pipe_ping", 5, 0.3, 0.6) \
        .add("scare_steps_above", 12, 0.5, -0.3).add("door_open", 17, 0.5).steps("step_metal", 19, 24) \
        .add("blackout", 24.5, 0.7)
    yield "3-industriel", Mix(m, 30).bed("bed_industrial", 2.2).steps("step_metal", 2, 9) \
        .add("scare_hull_groan", 6, 0.5, -0.5).add("scare_metal_knock", 14, 0.4, 0.8) \
        .bed("layer_heartbeat", 1.6, 15, 30).add("scare_vent_skitter", 19, 0.4, 0.2).add("vent_exit", 24, 0.5, 0.3)
    nest = Mix(m, 24).bed("bed_duct", 2.0)
    for i, at in enumerate(np.arange(2, 23, 1.7)):      # walking towards a mature nest, then standing there
        near = min(1.0, 0.05 + at / 16)
        nest.add("nest_pulse", at, 0.7 * near ** 2, 0.2, i)
        if i % 3 == 1:
            nest.add("nest_wet", at + 0.7, 0.5 * near ** 2, -0.2, i)
    yield "4-approche-d-un-nid", nest.steps("step_metal", 1, 15, 0.7, 0.25)
    creature = Mix(m, 26).bed("bed_dead", 5.0).bed("layer_dread", 2.0, 4)
    for i, at in enumerate(np.arange(4, 14, 0.62)):     # it comes closer, freezes in the light, and moves again
        creature.add("creature_step", at, 0.08 + 0.05 * i / 3, 0.6, i)
    creature.add("creature_breath", 9, 0.25, 0.5).add("flashlight_on", 14, 0.5).add("creature_freeze", 14.4, 0.5, 0.3)
    creature.add("creature_breath", 17, 0.35, 0.3, 1).add("flashlight_dying", 19, 0.5).add("creature_unfreeze", 20.5, 0.6, 0.2)
    yield "5-creature-figee-par-la-lampe", creature.add("creature_attack", 22.5, 0.8)
    yield "6-gravite-meteo-metro", Mix(m, 34).bed("bed_crew", 1.5).add("gravity_warning", 1, 0.5).add("gravity_lost", 5, 0.7) \
        .bed("gravity_void_loop", 2.5, 7, 15).add("gravity_restored", 14, 0.7).add("weather_strike", 19, 0.8, -0.3) \
        .bed("train_loop", 0.7, 23, 30, 3.0).add("train_arrive", 29, 0.5, 0.2)

    apex = Mix(m, 36).bed("bed_crew", 1.6, 0, 27).add("apex_surge", 3, 0.7)    # omens, her hum, the lamp off, too late
    apex.bed("apex_hum_loop", 0.10, 9, 15, 2.0).bed("apex_hum_loop", 0.28, 13, 28, 3.0).add("apex_drink", 14, 0.5, -0.4)
    apex.steps("step_metal", 5, 11, 0.7, 0.25).add("flashlight_off", 17, 0.5).add("apex_drink", 19, 0.6, 0.3, 1)
    yield "7-la-veilleuse", apex.add("apex_reach", 24.2, 0.6).add("apex_touch", 25, 0.8).add("blackout", 28, 0.7)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    with open(os.path.join(SOURCE, "manifest.json"), encoding="utf-8") as f:
        manifest = json.load(f)
    os.makedirs(sys.argv[1], exist_ok=True)
    for name, mix in scenes(manifest):
        out = np.tanh(mix.out * 0.9)
        out *= 0.9 / np.max(np.abs(out))
        with wave.open(os.path.join(sys.argv[1], name + ".wav"), "wb") as f:
            f.setnchannels(2)
            f.setsampwidth(2)
            f.setframerate(RATE)
            f.writeframes((out * 32767).astype("<i2").tobytes())
        print("%-32s %5.1f s  rms %5.1f dB" % (name, len(out) / RATE, 20 * np.log10(np.sqrt(np.mean(out ** 2)))))


if __name__ == "__main__":
    main()
