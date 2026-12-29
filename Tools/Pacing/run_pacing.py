#!/usr/bin/env python3
"""Plays hours of the game with the real rules of the Pacing Director (its C++ files, compiled against the few
basic types of Shim/), with and without it. Needs clang++ or g++, no Unreal, a few seconds.

    python3 Tools/Pacing/run_pacing.py            the comparison
    python3 Tools/Pacing/run_pacing.py --check    exit code 1 if a promise or a target is missed
    python3 Tools/Pacing/run_pacing.py --trace 3  one hour, line by line

The ship and the player are guesses (names in CAPITALS in play.cpp): this shows what the rules do, not that
the game is frightening. Run it after any change of PacingModel.cpp, PacingTypes.h or PacingSettings.cpp.
Numbers changed in DefaultGame.ini are not read.
"""
import argparse, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PLUGIN = os.path.join(HERE, "..", "..", "Plugins", "PacingDirector", "Source", "PacingDirector")


def build(folder):
    compiler = shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        sys.exit("clang++ or g++ is needed.")
    for name in ("PacingTypes", "PacingSettings"):
        open(os.path.join(folder, name + ".generated.h"), "w").close()
    program = os.path.join(folder, "play")
    subprocess.check_call([compiler, "-std=c++20", "-O2", "-I", os.path.join(HERE, "Shim"), "-I", folder, "-I", os.path.join(PLUGIN, "Public"),
                           os.path.join(HERE, "play.cpp"), os.path.join(PLUGIN, "Private", "PacingModel.cpp"),
                           os.path.join(PLUGIN, "Private", "PacingSettings.cpp"), "-o", program])
    return program


def stats(program, games):
    lines = subprocess.check_output([program, "stats", str(games)], text=True).splitlines()
    return [{key: float(value) for key, value in (pair.split("=") for pair in line.split())} for line in lines]


ROWS = [
    ("problems_per_hour", "Pannes par heure"), ("reveals_per_hour", "Créatures qui se montrent, par heure"),
    ("pileups_per_hour", "Deux menaces à moins de 20 s, par heure"), ("longest_silence_out_min", "Plus long silence en sortie (min)"),
    ("crests_per_hour", "Sommets par heure"), ("calm", "Part du temps au calme"), ("rising", "Part du temps en montée"),
    ("crest", "Part du temps au sommet"), ("longest_crest", "Plus long sommet (s)"), ("longest_wait", "Plus longue attente imposée (s)"),
]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--trace", type=int)
    parser.add_argument("--games", type=int, default=200)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        program = build(folder)
        if args.trace is not None:
            return subprocess.call([program, "trace", str(args.trace)])
        wrong = subprocess.run([program, "rules"], capture_output=True, text=True).stdout
        without, paced = stats(program, args.games)
    print("%-45s %10s %10s" % ("", "sans", "avec"))
    for key, label in ROWS:
        print("%-45s %10.2f %10.2f" % (label, without[key], paced[key]))
    targets = [
        ("moitié moins de menaces empilées", paced["pileups_per_hour"] <= 0.5 * without["pileups_per_hour"]),
        ("presque autant de pannes (le directeur déplace, il n'annule pas)", paced["problems_per_hour"] >= 0.92 * without["problems_per_hour"]),
        ("pas de silences plus longs", paced["longest_silence_out_min"] <= without["longest_silence_out_min"]),
        ("5 à 12 sommets par heure", 5 <= paced["crests_per_hour"] <= 12),
        ("un quart du temps au calme, à peu près", 0.2 <= paced["calm"] <= 0.4),
        ("aucune attente de plus de 5 min", paced["longest_wait"] <= 300),
    ]
    missed = [name for name, reached in targets if not reached]
    print(wrong.strip() or "Règles : toutes tenues.")
    print("Objectifs manqués : " + ", ".join(missed) if missed else "Objectifs : tous atteints.")
    return 1 if args.check and (wrong or missed) else 0


if __name__ == "__main__":
    sys.exit(main())
