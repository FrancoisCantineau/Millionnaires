#!/usr/bin/env python3
"""Makes the placeholder sounds: python3 Tools/Sounds/make_sounds.py [name ...] (needs numpy, scipy).

Writes SourceArt/Audio/Placeholder/<Group>/<name>.wav and manifest.json (read by the Unreal script
Content/Python/ship_sounds). Same seed, same file: running it twice changes nothing.
"""
import json
import os
import sys
from concurrent.futures import ProcessPoolExecutor

import sounds
import synth

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "SourceArt", "Audio", "Placeholder")


def make(job):
    name, v = job
    d = sounds.REGISTRY[name]
    x = synth.presence(synth.np.asarray(sounds.render(name, v)), d["sr"])
    x = synth.normalize(x, d["peak"], d["rms"])
    if d["rms"] is None:
        x = synth.tame(x, d["sr"])
    if not d["loop"]:   # no click at either end
        n = min(len(x) // 4, int(0.004 * d["sr"]))
        x[-n:] *= synth.np.linspace(1, 0, n)
    folder = os.path.join(OUT, d["group"])
    os.makedirs(folder, exist_ok=True)
    synth.write(os.path.join(folder, sounds.file_name(name, v) + ".wav"), x, d["sr"])
    return name, v, round(len(x) / d["sr"], 2)


def main():
    wanted = sys.argv[1:] or list(sounds.REGISTRY)
    jobs = [(n, v) for n in wanted for v in range(sounds.REGISTRY[n]["variants"])]
    with ProcessPoolExecutor(max_workers=3) as pool:
        done = list(pool.map(make, jobs))
    path = os.path.join(OUT, "manifest.json")
    manifest = {}
    if sys.argv[1:] and os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            manifest = json.load(f)
    for name, v, seconds in done:
        d = sounds.REGISTRY[name]
        entry = manifest.setdefault(name, {})
        entry.update(group=d["group"], attenuation=d["attenuation"], loop=d["loop"])
        if v == 0:
            entry["files"] = []
        entry["files"].append({"name": sounds.file_name(name, v), "seconds": seconds})
    with open(path, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=1, sort_keys=True)
        f.write("\n")
    print("%d sound(s), %d file(s) in %s" % (len(wanted), len(done), OUT))


if __name__ == "__main__":
    main()
