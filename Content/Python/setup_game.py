"""Editor console: py setup_game.py            creates all the content of the game, in the right order

  --list              shows the scripts and their order, runs nothing
  --dry               each script says what it would do. On a first run, later scripts complain about assets
                      the earlier ones would have made: normal
  --from NAME         starts at that script
  --only NAME ...     only those
  --gallery           then builds the test level L_TestGallery (tg_build.py)
  --overwrite         remakes existing assets. ERASES what was changed by hand in them: use it with --only
  --force             runs even if the C++ does not seem compiled

Existing assets are left alone, so it can be run again after every update. No level is touched
(except L_TestGallery with --gallery). A script that fails does not stop the others.
Report: Saved/MiseEnPlace/contenu.txt. Guide: Docs/MiseEnPlace/README.md. Order: game_setup/order.py.
"""
import importlib
import sys

import game_setup.order
import game_setup.runner

for module in (game_setup.order, game_setup.runner):
    importlib.reload(module)
from game_setup import order, runner


def values(option):
    """What follows an option, up to the next one."""
    args = sys.argv[1:]
    if option not in args:
        return []
    rest = args[args.index(option) + 1:]
    stop = next((i for i, a in enumerate(rest) if a.startswith("--")), len(rest))
    return rest[:stop]


def main():
    known = {"--list", "--dry", "--from", "--only", "--gallery", "--overwrite", "--force"}
    wrong = [a for a in sys.argv[1:] if a.startswith("--") and a not in known]
    if wrong:
        runner.warn("! Option inconnue : %s. Options : %s" % (" ".join(wrong), " ".join(sorted(known))))
        return
    for option in ("--from", "--only"):
        if option in sys.argv and not values(option):
            runner.warn("! %s attend un nom de script (py setup_game.py --list)" % option)
            return
    if "--list" in sys.argv:
        for index, (name, label) in enumerate(order.SCRIPTS, 1):
            runner.say("%2d  %-27s %s" % (index, name, label))
        return
    if "--overwrite" in sys.argv and "--only" not in sys.argv and "--force" not in sys.argv:
        runner.warn("! --overwrite efface les réglages faits à la main dans tout le contenu. Dire lesquels refaire : "
                    "py setup_game.py --overwrite --only missions_content (ou ajouter --force pour tout refaire)")
        return
    try:
        runner.run(only=values("--only"), start=(values("--from") or [None])[0], gallery="--gallery" in sys.argv,
                   options=[o for o in ("--dry", "--overwrite") if o in sys.argv], force="--force" in sys.argv)
    except ValueError as exc:
        runner.warn("! %s" % exc)


main()
