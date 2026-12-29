"""Lance les tests automatiques du jeu dans Unreal, sans fenêtre, et dit en français ce qui marche ou non.

    Tools\\GameTests\\lancer_tests.bat                    tout
    Tools\\GameTests\\lancer_tests.bat Dispatch Loop      ces systèmes seulement
    Tools\\GameTests\\lancer_tests.bat --liste            ce qui est vérifié, sans rien lancer
    Tools\\GameTests\\lancer_tests.bat --lire             relit le dernier résultat

Il faut que le projet soit compilé. Code de sortie : 0 tout va bien, 1 un test a échoué, 2 les tests n'ont pas pu tourner.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time

from titles import SYSTEMS, TITLES

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "Saved", "TestsAuto")
PREFIX = "GameCheck"
ENGINE_VERSION = "5.7"
SHARED_FROM = 3         # the same message in that many tests is told once
MAX_LAUNCHES = 4        # after a crash, the tests left are launched again without the guilty one


class CannotRun(Exception):
    """Nothing to blame on the game: the tests could not be launched."""


# ---------------------------------------------------------------- engine

def find_editor(given):
    folders = [given, os.environ.get("UE_ROOT")]
    if os.name == "nt":
        import winreg
        for hive, key, value in ((winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\EpicGames\Unreal Engine\%s" % ENGINE_VERSION, "InstalledDirectory"),):
            try:
                with winreg.OpenKey(hive, key, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as handle:
                    folders.append(winreg.QueryValueEx(handle, value)[0])
            except OSError:
                pass
    folders.append(r"C:\Program Files\Epic Games\UE_%s" % ENGINE_VERSION)
    for folder in filter(None, folders):
        exe = os.path.join(folder, "Engine", "Binaries", "Win64", "UnrealEditor-Cmd.exe")
        if os.path.isfile(exe):
            return exe
    raise CannotRun("Unreal %s introuvable. Donner son dossier : lancer_tests.bat --moteur \"D:\\...\\UE_%s\"" % (ENGINE_VERSION, ENGINE_VERSION))


def check_compiled(root=ROOT):
    built = os.path.join(root, "Plugins", "GameLoopChecks", "Binaries", "Win64")
    if not os.path.isdir(built) or not any(name.endswith(".dll") for name in os.listdir(built)):
        raise CannotRun("Le projet n'est pas compilé (ou pas depuis l'ajout des tests). Le compiler en Development Editor, puis relancer.")


def launch(exe, wanted, folder, minutes):
    """One run of the editor. True if it ended by itself."""
    os.makedirs(folder)
    project = os.path.join(ROOT, "Millionnaires.uproject")
    command = [exe, project, "-ExecCmds=Automation RunTests %s;Quit" % "+".join(wanted), "-TestExit=Automation Test Queue Empty",
               "-ReportExportPath=" + folder, "-abslog=" + os.path.join(folder, "unreal.log"),
               "-SaveSlotPrefix=AutoTest", "-unattended", "-nopause", "-nosplash", "-nullrhi", "-nosound"]
    # Python quotes the whole argument; Unreal wants the quotes after the "=".
    line = " ".join('%s="%s"' % tuple(part.split("=", 1)) if part.startswith("-") and " " in part and "=" in part
                    else '"%s"' % part if " " in part else part for part in command)
    process = subprocess.Popen(line if os.name == "nt" else command, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    end = time.time() + minutes * 60
    try:
        while process.poll() is None:
            if time.time() > end:
                process.kill()
                process.wait()
                return False
            time.sleep(1)
    except KeyboardInterrupt:
        process.kill()
        raise
    return True


# ---------------------------------------------------------------- reading

def read_text(path):
    with open(path, "rb") as handle:
        data = handle.read()
    if data[:2] in (b"\xff\xfe", b"\xfe\xff"):
        return data.decode("utf-16", "replace")
    return data.decode("utf-8-sig", "replace")


def read_run(folder):
    """{test: {"state", "errors", "warnings"}}, and what the log says of a crash."""
    results = {}
    log = os.path.join(folder, "unreal.log")
    lines = read_text(log).splitlines() if os.path.isfile(log) else []
    running = None
    for line in lines:
        started = re.search(r"Test Started\. Name=\{.*?\} Path=\{(.+?)\}", line)
        if started:
            running = started.group(1)
            continue
        done = re.search(r"Test Completed\. Result=\{(.+?)\} Name=\{.*?\} Path=\{(.+?)\}", line)
        if done:
            state = done.group(1).lower()
            results[done.group(2)] = {"state": "ok" if state.startswith(("success", "pass")) else "skipped" if state.startswith("skip") else "failed", "errors": [], "warnings": []}
            running = None
    report = os.path.join(folder, "index.json")
    if os.path.isfile(report):
        try:
            tests = json.loads(read_text(report)).get("tests", [])
        except ValueError:
            tests = []
        for test in tests:
            state = str(test.get("state", "")).lower()
            entry = {"state": "ok" if state.startswith("success") else "failed" if state.startswith("fail") else "skipped", "errors": [], "warnings": []}
            for item in test.get("entries", []):
                event = item.get("event", {})
                kind = str(event.get("type", "")).lower()
                if kind in ("error", "warning"):
                    entry[kind + "s"].append(event.get("message", "").strip())
            if state in ("notrun", "inprocess") and test.get("fullTestPath") not in results:
                continue        # never started: told as "not run"
            results[test.get("fullTestPath", test.get("testDisplayName", "?"))] = entry
    crash = next((line for line in lines if re.search(r"Fatal error|Unhandled Exception|Assertion failed|appError called", line)), None)
    missing = next((line for line in lines if re.search(r"could not be (found|loaded).*module|modules are missing|built with a different engine version|Incompatible or missing module", line, re.I)), None)
    clean = lambda line: re.sub(r"^(\[[^\]]*\])+", "", line).strip() if line else None
    if running in results:
        running = None
    return results, {"during": running, "crash": clean(crash), "missing": clean(missing), "log": bool(lines)}


# ---------------------------------------------------------------- report

def system_of(test):
    parts = test.split(".")
    return parts[1] if len(parts) > 1 else test


def write_report(expected, results, notes):
    """The text of the report and the exit code."""
    known = [test for test in TITLES if test in expected] + sorted(t for t in expected if t not in TITLES)
    known += sorted(t for t in results if t not in known)
    passed = [t for t in known if results.get(t, {}).get("state") == "ok"]
    failed = [t for t in known if results.get(t, {}).get("state") == "failed"]
    absent = [t for t in known if t not in passed and t not in failed]
    out = []
    if not results:
        out.append("AUCUN TEST N'A TOURNÉ.")
    elif failed or absent:
        head = []
        if failed:
            head.append("%d en échec" % len(failed))
        if absent:
            head.append("%d pas lancé%s" % (len(absent), "s" if len(absent) > 1 else ""))
        out.append("%d tests : %d réussis, %s." % (len(known), len(passed), ", ".join(head)))
    else:
        out.append("TOUT EST BON : %d tests réussis." % len(passed))
    out += ["  ! " + note for note in notes]

    where = {}
    for test in failed:
        for message in dict.fromkeys(results[test]["errors"]):
            where.setdefault(message, []).append(test)
    shared = {message: tests for message, tests in where.items() if len(tests) >= SHARED_FROM}
    if shared:
        out += ["", "LA MÊME ERREUR DANS PLUSIEURS TESTS (à corriger d'abord)"]
        for message, tests in sorted(shared.items(), key=lambda pair: -len(pair[1])):
            out.append("  - dans %d tests : %s" % (len(tests), message))

    systems = list(SYSTEMS) + sorted({system_of(t) for t in known} - set(SYSTEMS))
    for system in systems:
        tests = [t for t in known if system_of(t) == system]
        if not tests:
            continue
        out += ["", SYSTEMS.get(system, system)]
        for test in tests:
            mark = "OK    " if test in passed else "ÉCHEC " if test in failed else "  ?   "
            out.append("  %s %s" % (mark, TITLES.get(test, test)))
            if test in failed:
                out.append("           %s" % test)
                errors = [m for m in dict.fromkeys(results[test]["errors"]) if m not in shared]
                out += ["           > " + message for message in errors[:8]]
                if len(errors) > 8:
                    out.append("           > et %d autres" % (len(errors) - 8))
                if not results[test]["errors"]:
                    out.append("           > pas de détail : voir unreal.log")

    warnings = {}
    for test in known:
        for message in dict.fromkeys(results.get(test, {}).get("warnings", [])):
            warnings.setdefault(message, []).append(test)
    if warnings:
        missing = [m for m in warnings if m.startswith("Missing content")]
        others = len(warnings) - len(missing)
        out.append("")
        if missing:
            out.append("Contenus cités dans les réglages mais absents : %d. Lancer « py setup_game.py » dans l'éditeur." % len(missing))
            out += ["  - " + m for m in missing[:10]]
            if len(missing) > 10:
                out.append("  - et %d autres (index.json)" % (len(missing) - 10))
        if others:
            out.append("%d avertissement%s sans gravité, dans index.json." % (others, "s" if others > 1 else ""))
    if failed or absent or not results:
        out += ["", "À envoyer à Claude : ce rapport, et unreal.log à côté."]
    return "\n".join(out) + "\n", 2 if not results else 1 if failed or absent else 0


# ---------------------------------------------------------------- main

def choose(systems):
    if not systems:
        return list(TITLES)
    chosen = [t for t in TITLES if any(t.lower().startswith((s if s.lower().startswith(PREFIX.lower() + ".") else PREFIX + "." + s).lower()) for s in systems)]
    if not chosen:
        raise CannotRun("Aucun test pour « %s ». Les systèmes : %s" % (" ".join(systems), ", ".join(SYSTEMS)))
    return chosen


def collect(folders, limit_hit=False):
    results, notes, last = {}, [], None
    for folder in folders:
        run, last = read_run(folder)
        results.update(run)
        if last["during"]:
            crashed = last["during"]
            reason = last["crash"] or ("le temps permis est dépassé" if limit_hit else "l'éditeur s'est arrêté sans rien dire")
            results[crashed] = {"state": "failed", "errors": ["Unreal s'est arrêté pendant ce test : " + reason], "warnings": []}
            notes.append("Unreal s'est arrêté pendant « %s »." % TITLES.get(crashed, crashed))
        elif last["missing"]:
            notes.append("Des modules ne se chargent pas, recompiler : " + last["missing"])
        elif last["crash"]:
            notes.append("Unreal a planté : " + last["crash"])
    if limit_hit:
        notes.append("Le temps permis est dépassé (--minutes pour en donner plus).")
    if not results and last and not notes:
        notes.append("Unreal a démarré mais n'a trouvé aucun test : le projet compilé est-il à jour ?" if last["log"] else "Unreal n'a pas écrit de journal : l'ouvrir une fois à la main pour voir pourquoi.")
    return results, notes


def finish(expected, folders, limit_hit=False):
    results, notes = collect(folders, limit_hit)
    text, code = write_report(expected, results, notes)
    path = os.path.join(OUT, "rapport.txt")
    with open(path, "w", encoding="utf-8-sig") as handle:
        handle.write(text)
    print(text)
    print("Rapport : " + path)
    return code


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("systems", nargs="*", metavar="système")
    parser.add_argument("--liste", action="store_true", help="ce qui est vérifié")
    parser.add_argument("--lire", action="store_true", help="relire le dernier résultat")
    parser.add_argument("--moteur", help="dossier d'Unreal, s'il n'est pas trouvé tout seul")
    parser.add_argument("--minutes", type=float, default=30.0, help="temps permis à chaque lancement (30)")
    args = parser.parse_args()
    try:
        expected = choose(args.systems)
        if args.liste:
            for system, name in SYSTEMS.items():
                tests = [t for t in expected if system_of(t) == system]
                if tests:
                    print("%s (%s)" % (name, system))
                    print("".join("  - %s\n" % TITLES[t] for t in tests))
            return 0
        if args.lire:
            folders = sorted(os.path.join(OUT, d) for d in os.listdir(OUT) if d.startswith("lancement")) if os.path.isdir(OUT) else []
            if not folders:
                raise CannotRun("Pas encore de résultat à relire.")
            asked = os.path.join(OUT, "demande.json")
            if not args.systems and os.path.isfile(asked):
                expected = json.loads(read_text(asked))     # only what was asked for that time
            return finish(expected, folders)
        exe = find_editor(args.moteur)
        check_compiled()
        shutil.rmtree(OUT, ignore_errors=True)
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, "demande.json"), "w", encoding="utf-8") as handle:
            json.dump(expected, handle)
        folders, left, limit_hit = [], expected, False
        while left and len(folders) < MAX_LAUNCHES:
            folder = os.path.join(OUT, "lancement%d" % (len(folders) + 1))
            print("Unreal lance %d tests, sans fenêtre. La première fois peut être longue..." % len(left), flush=True)
            limit_hit = not launch(exe, [PREFIX] if left == list(TITLES) else left, folder, args.minutes)
            folders.append(folder)
            results, info = read_run(folder)
            if not info["during"]:
                break           # it went to the end, or never began: launching again would change nothing
            left = [t for t in left if t not in results and t != info["during"]]
        return finish(expected, folders, limit_hit)
    except CannotRun as problem:
        print("LES TESTS N'ONT PAS PU TOURNER. " + str(problem))
        return 2


if __name__ == "__main__":
    sys.exit(main())
