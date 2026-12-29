"""Editor console: py check_level.py       what is missing or badly set in the open level, and what to do about it

  --step 4 5          those steps of the guide in detail, with what is not placed yet
  --all               everything, what is fine included
  --select            selects the actors to correct (--select 3 : only the one of point 3)
  --fix-streaming     unticks "Is Spatially Loaded" on the actors the game must find from afar (Ctrl+Z undoes it)

Without option: what blocks the first loop, and every actor badly set. Reads only (except --fix-streaming, one
setting): it places, moves and saves nothing. Full report: Saved/MiseEnPlace/niveau.txt.
Guide: Docs/MiseEnPlace/README.md. Rules: game_setup/rules.py.
"""
import importlib
import sys

import unreal

import game_setup.level
import game_setup.order
import game_setup.runner
import game_setup.rules
import game_setup.checker

for module in (game_setup.level, game_setup.order, game_setup.runner, game_setup.rules, game_setup.checker):
    importlib.reload(module)


def numbers(option):
    found = []
    if option in sys.argv:
        for arg in sys.argv[sys.argv.index(option) + 1:]:
            if not arg.isdigit():
                break
            found.append(int(arg))
    return found


def main():
    known = ("--step", "--all", "--select", "--fix-streaming")
    wrong = [a for a in sys.argv[1:] if a.startswith("--") and a not in known]
    if wrong:
        unreal.log_warning("[niveau] ! Option inconnue : %s. Options : %s" % (" ".join(wrong), " ".join(known)))
        return
    if "--step" in sys.argv and not numbers("--step"):
        unreal.log_warning("[niveau] ! --step attend un numéro d'étape, de 1 à 9")
        return
    game_setup.checker.run(steps=numbers("--step"), everything="--all" in sys.argv, fix_streaming="--fix-streaming" in sys.argv,
                           select=numbers("--select") if "--select" in sys.argv else None)


main()
