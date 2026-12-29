"""Runs the content scripts one after the other and says plainly what went wrong. See setup_game.py."""
import os
import re
import runpy
import sys
import time
import traceback

import unreal

from . import order

HERE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
PREFIX = "[mise en place] "
# One class per group of plugins: missing = not compiled, or its plugin is disabled.
CLASSES = ["MissionAreaVolume", "RepairPoint", "TerminalActor", "MissionCampaignDefinition", "RecoveryPoint", "ShortcutDoor",
           "ZoneVolume", "UpgradeWorkbench", "OnboardingAnchorComponent", "CreatureNestSite", "GrowthHeart", "PlanetWeatherRig",
           "ZeroGravityVolume", "TraversalMovesComponent", "SabotageSite", "IntercomStation", "WeaponSaveComponent"]
TAGS = ["Objective.SubstationB.Relay", "Zone.Technical.Substation", "Shortcut.Base.ServiceDoor", "Area.ControlRoom"]


def say(text):
    unreal.log(PREFIX + text)


def warn(text):
    unreal.log_warning(PREFIX + text)


def report_folder():
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "MiseEnPlace")
    os.makedirs(folder, exist_ok=True)
    return folder


def takes(script, option):
    with open(os.path.join(HERE, script + ".py"), encoding="utf-8") as f:
        return '"%s"' % option in f.read()


# ---- Before starting ------------------------------------------------------------------------------

def playing():
    try:
        return bool(unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).is_in_play_in_editor())
    except Exception:
        return False


def tag_known(name):
    return bool(unreal.GameplayTag().import_text('(TagName="%s")' % name))


def blockers():
    """What makes running pointless, in French. Empty = go."""
    found = []
    if playing():
        found.append("Le jeu tourne : arrêter le Play, puis relancer.")
    missing = [name for name in CLASSES if not hasattr(unreal, name)]
    if len(missing) > len(CLASSES) // 2:
        found.append("Le C++ de cette version n'est pas compilé (classes absentes : %s). Compiler, rouvrir l'éditeur, relancer."
                     % ", ".join(missing[:5]))
    return found


def doubts():
    """Worth saying, not worth stopping for."""
    found = []
    missing = [name for name in CLASSES if not hasattr(unreal, name)]
    if missing:
        found.append("Classes absentes : %s. Plugin désactivé, ou compilation incomplète." % ", ".join(missing))
    unknown = [name for name in TAGS if not tag_known(name)]
    if unknown:
        found.append("Tags inconnus : %s. Redémarrer l'éditeur après avoir récupéré le code." % ", ".join(unknown))
    return found


# ---- One script -----------------------------------------------------------------------------------

class Listener(object):
    """Keeps what a script says while it runs. Scripts mark their problems with "!", at any log level."""

    def __init__(self):
        self.problems = []

    def keep(self, text, bad):
        text = str(text)
        body = re.sub(r"^\s*\[[^\]]*\]\s*", "", text)
        if not (bad or body.lstrip().startswith("!")):
            return
        body = body.strip().lstrip("! ").strip()
        if body and body not in self.problems:      # scripts repeat them in their summary
            self.problems.append(body)

    def __enter__(self):
        self.saved = (unreal.log, unreal.log_warning, unreal.log_error)
        log, warning, error = self.saved

        def on_log(text, *a):
            self.keep(text, False)
            log(text)

        def on_warning(text, *a):
            self.keep(text, True)
            warning(text)

        def on_error(text, *a):
            self.keep(text, True)
            error(text)

        unreal.log, unreal.log_warning, unreal.log_error = on_log, on_warning, on_error
        return self

    def __exit__(self, *exc):
        unreal.log, unreal.log_warning, unreal.log_error = self.saved


def run_one(script, options):
    """Problems of one script. A crash is a problem like another: the next ones still run."""
    argv = sys.argv
    sys.argv = [script + ".py"] + [o for o in options if takes(script, o)]
    with Listener() as heard:
        try:
            runpy.run_path(os.path.join(HERE, script + ".py"), run_name="__main__")
        except SystemExit:
            pass
        except Exception as exc:
            last = traceback.extract_tb(exc.__traceback__)[-1]
            heard.problems.append("arrêté : %s: %s (%s, ligne %d)" % (type(exc).__name__, exc, os.path.basename(last.filename), last.lineno))
        finally:
            sys.argv = argv
    return heard.problems


# ---- All of them ----------------------------------------------------------------------------------

def choose(only=(), start=None):
    """Scripts to run, in order. Raises ValueError on an unknown name."""
    clean = lambda name: name[:-3] if name.endswith(".py") else name
    only, start = [clean(n) for n in only], clean(start) if start else None
    unknown = [n for n in only + ([start] if start else []) if n not in order.NAMES]
    if unknown:
        raise ValueError("Script inconnu : %s. Liste : py setup_game.py --list" % ", ".join(unknown))
    names = [n for n in order.NAMES if not only or n in only]
    return names[names.index(start):] if start in names else names


def run(only=(), start=None, options=(), gallery=False, force=False):
    """Runs everything. Returns {script: problems}, or None when it did not start."""
    stops = blockers()
    for text in stops:
        warn("! " + text)
    if stops and not force:
        return None
    notes = doubts()
    for text in notes:
        warn("! " + text)

    names = choose(only, start) + ([order.GALLERY] if gallery else [])
    labels = dict(order.SCRIPTS)
    labels[order.GALLERY] = "Galerie de test L_TestGallery"
    results, seconds = {}, {}
    with unreal.ScopedSlowTask(len(names), "Mise en place du contenu") as task:
        task.make_dialog(True)
        for index, name in enumerate(names, 1):
            if task.should_cancel():
                warn("! Arrêté à la demande avant %s. Reprendre : py setup_game.py --from %s" % (name, name))
                break
            task.enter_progress_frame(1, labels[name])
            say("%d/%d  %s : %s" % (index, len(names), name, labels[name]))
            began = time.time()
            results[name] = run_one(name, options)
            seconds[name] = time.time() - began

    lines = ["Mise en place du contenu, %s" % time.strftime("%d/%m/%Y %H:%M")]
    lines += ["Options : " + " ".join(options)] if options else []
    lines += ["ATTENTION  " + text for text in stops + notes]
    for name in names:
        if name not in results:
            lines.append("PAS LANCÉ  %s" % name)
            continue
        found = results[name]
        lines.append("%s  %s (%.0f s)" % ("À VOIR   " if found else "OK       ", name, seconds[name]))
        lines += ["             " + text for text in found]
    path = os.path.join(report_folder(), "contenu.txt")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    bad = [name for name in results if results[name]]
    say("===== bilan =====")
    for name in bad:
        for text in results[name]:
            warn("! %s : %s" % (name, text))
    say("%d script(s) lancé(s), %d sans remarque. Rapport : %s" % (len(results), len(results) - len(bad), path))
    if bad:
        say("Après correction, relancer seulement ceux-là : py setup_game.py --only %s" % " ".join(bad))
    elif "--dry" not in options:
        say("Suite : ouvrir le niveau, puis py check_level.py. Guide : Docs/MiseEnPlace/README.md")
    return results
