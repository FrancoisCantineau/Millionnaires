"""Moves the project's own content from /Game/Millionnaires/... back to François's numbered folders at the
root of Content (2026-12-06), numbers x10: 10-Arts, 20-Blueprints, 30-Game_Settings, 40-Levels, 50-UI, 60-Assets.
Third-party packs are not touched.

Each asset goes back to the sub-path it had before the #65 reorganization (read from the
+PackageRedirects of Config/DefaultEngine.ini), with only its top folder renamed. Assets that were
loose at the /Game root, the other non-numbered root folders (AI_TEST, FirstPerson, Variant_Shooter)
and the assets added since #65 are filed by EXTRA_RULES.

Steps (each one is rerunnable; plain "python" works for the steps that do not need the editor):
  python  restore_numbered_folders.py --dry              plan -> Saved/RestoreNumbered/plan.json, moves nothing
  python  restore_numbered_folders.py --prepare-config   (editor CLOSED) backs up the .ini files and blanks the
                                                         settings naming our assets (see LESSONS)
  editor: py restore_numbered_folders.py --move          (full editor) moves the assets, World Partition maps by Save As
  python  restore_numbered_folders.py --finalize-config  (editor CLOSED) rewrites the CoreRedirects (every old path ->
                                                         final path, no chains) and puts the settings back, new paths
  editor: py restore_numbered_folders.py --fixup         (fresh full editor) re-saves every package that still names an
                                                         old path, deletes the redirectors and the empty folders
  editor: py restore_numbered_folders.py --verify        lists references that fail to resolve -> Saved/RestoreNumbered

LESSONS (from reorganize_content.py, 2026-12-06):
- Full editor only: in the -run=pythonscript commandlet rename_assets leaves copies and loses redirectors.
- rename_assets asks "Source code, config INI ... Continue?" when a native class default object (the project
  settings read from the .ini files) references a moved asset; -unattended answers Cancel and the whole batch
  fails. Hence --prepare-config, which blanks those settings while the editor moves the assets.
- World Partition maps are moved by Save As: rename_assets leaves their unloaded external actors behind.
- One +PackageRedirects per moved package keeps every old reference (packs, old paths in docs) working.
"""
import json
import os
import re
import shutil
import sys

try:
    import unreal
except ImportError:  # plain python: --dry, --prepare-config, --finalize-config
    unreal = None

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
CONTENT = os.path.join(ROOT, "Content")
CONFIG = os.path.join(ROOT, "Config")
SAVED_CONFIG = os.path.join(ROOT, "Saved", "Config")
OUT = os.path.join(ROOT, "Saved", "RestoreNumbered")
ENGINE_INI = os.path.join(CONFIG, "DefaultEngine.ini")
INI_ENCODING = "cp1252"  # DefaultEngine.ini has no BOM and one redirect with "téléchargement"

SRC = "/Game/Millionnaires"

TOP = {
    "01-Arts": "10-Arts",
    "02_Blueprints": "20-Blueprints",
    "03-Game_Settings": "30-Game_Settings",
    "04-Levels": "40-Levels",
    "05-UI": "50-UI",
    "06-Assets": "60-Assets",
}

# Old (pre-#65) path -> final path, for what did not live in a numbered folder. First match wins;
# a rule ending in "/" maps a folder (sub-paths kept), otherwise one package.
EXTRA_RULES = [
    ("/Game/AI_TEST/", "/Game/20-Blueprints/Ennemy/MainEnemy/"),
    ("/Game/FirstPerson/", "/Game/40-Levels/Testing/FirstPerson/"),
    ("/Game/Variant_Shooter/Anims/", "/Game/20-Blueprints/Weapon/Animations/"),
    ("/Game/Variant_Shooter/Blueprints/BP_ShooterGameModeTest", "/Game/30-Game_Settings/BP_ShooterGameModeTest"),
    ("/Game/Variant_Shooter/Blueprints/BP_ShooterGameMode", "/Game/30-Game_Settings/BP_ShooterGameModeTest"),
    ("/Game/Variant_Shooter/Blueprints/BP_ShooterCharacter", "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"),
    # Loose at the /Game root before #65.
    ("/Game/BP_ItemContainer", "/Game/20-Blueprints/Items/BP_ItemContainer"),
    ("/Game/BP_MetroStation", "/Game/20-Blueprints/ProceduralMap/Train/BP_MetroStation"),
    ("/Game/BP_TrainSignal", "/Game/20-Blueprints/ProceduralMap/Train/BP_TrainSignal"),
    ("/Game/BP_MillionnairePlayerState", "/Game/20-Blueprints/Player/BP_MillionnairePlayerState"),
    ("/Game/BP_Speaker", "/Game/20-Blueprints/ProceduralMap/Speakers/BP_Speaker"),
    ("/Game/MyClassicTraversalActor", "/Game/20-Blueprints/TraversalSystem/MyClassicTraversalActor"),
    ("/Game/MyWeaponBase", "/Game/20-Blueprints/Weapon/RootLeftover/MyWeaponBase"),
    ("/Game/Lights", "/Game/20-Blueprints/ProceduralMap/Lights/Lights"),
    ("/Game/TrainTest", "/Game/20-Blueprints/ProceduralMap/Train/Tests/TrainTest"),
    ("/Game/TrainTest1", "/Game/20-Blueprints/ProceduralMap/Train/Tests/TrainTest1"),
    ("/Game/TrainTest2", "/Game/20-Blueprints/ProceduralMap/Train/Tests/TrainTest2"),
    ("/Game/WagonTest", "/Game/20-Blueprints/ProceduralMap/Train/Tests/WagonTest"),
    ("/Game/DA_ChallengeDa", "/Game/30-Game_Settings/Data/Tests/DA_ChallengeDa"),
    ("/Game/DA_InputChallengeTest", "/Game/30-Game_Settings/Data/Tests/DA_InputChallengeTest"),
    ("/Game/DA_ItemTest", "/Game/30-Game_Settings/Data/Tests/DA_ItemTest"),
    ("/Game/DA_ItemTest1", "/Game/30-Game_Settings/Data/Tests/DA_ItemTest1"),
    ("/Game/DA_TestDialogue", "/Game/30-Game_Settings/Data/Tests/DA_TestDialogue"),
    ("/Game/DA_TestQiest", "/Game/30-Game_Settings/Data/Tests/DA_TestQiest"),
    ("/Game/NewDataAsset", "/Game/30-Game_Settings/Data/Tests/NewDataAsset"),
    ("/Game/NewSoundEffectSourcePreset", "/Game/10-Arts/Audio/Speakers/NewSoundEffectSourcePreset"),
    ("/Game/NewSoundEffectSourcePreset1", "/Game/10-Arts/Audio/Speakers/NewSoundEffectSourcePreset1"),
    ("/Game/NewSoundEffectSourcePresetChain", "/Game/10-Arts/Audio/Speakers/NewSoundEffectSourcePresetChain"),
    ("/Game/WBP_ContainerWidgetBase", "/Game/50-UI/Inventory/WBP_ContainerWidgetBase"),
    ("/Game/WBP_ContainerWidgetSlot", "/Game/50-UI/Inventory/WBP_ContainerWidgetSlot"),
    ("/Game/WBP_DialogueChoiceButton", "/Game/50-UI/Dialogue/WBP_DialogueChoiceButton"),
    ("/Game/WBP_DialogueTest", "/Game/50-UI/Dialogue/WBP_DialogueTest"),
    ("/Game/WBP_JournalEntry", "/Game/50-UI/Quests/WBP_JournalEntry"),
    ("/Game/WBP_QuestJournal", "/Game/50-UI/Quests/WBP_QuestJournal"),
    ("/Game/WBP_TrainStationSignal", "/Game/50-UI/Metro/WBP_TrainStationSignal"),
    ("/Game/apexbeats-dew-252228", "/Game/10-Arts/Audio/Music/apexbeats-dew-252228"),
    ("/Game/freesound_community-030320_victoria-train-station-announcement-and-ambience-74226",
     "/Game/10-Arts/Audio/Announcements/freesound_community-030320_victoria-train-station-announcement-and-ambience-74226"),
]

# Added after #65 (no old path): current path -> final path (folder rules end in "/").
NEW_RULES = [
    (SRC + "/Maps/Quarters/", "/Game/40-Levels/Quarters/"),
    (SRC + "/World/Lights/Configs/Quarters/", "/Game/30-Game_Settings/Data/ProceduralMap/Lights/Quarters/"),
    (SRC + "/Art/Materials/Quarters/", "/Game/10-Arts/Materials/Quarters/"),
    (SRC + "/Art/Meshes/Quarters/", "/Game/10-Arts/Meshes/Quarters/"),
    (SRC + "/Sandbox/", "/Game/40-Levels/Testing/Sandbox/"),
]

# Project settings that name our assets (blanked by --prepare-config, restored by --finalize-config).
SETTING_KEYS = ("EditorStartupMap", "GameInstanceClass", "GameDefaultMap", "GlobalDefaultGameMode",
                "GlobalDefaultServerGameMode", "TransitionMap", "ServerDefaultMap", "SimpleMapName",
                "ContentBrowserTab1.SelectedPaths", "LastLevel", "ContentBrowserDrawer.SelectedPaths")


def log(msg):
    msg = "[RestoreNumbered] " + msg
    if unreal:
        unreal.log_warning(msg)
    print(msg)


def _apply_rules(path, rules):
    for src, dst in rules:
        if src.endswith("/"):
            if path.startswith(src):
                return dst + path[len(src):]
        elif path == src:
            return dst
    return None


def final_of_old(old):
    """Pre-#65 path -> final path, or None when unknown."""
    parts = old.split("/")  # ['', 'Game', top, ...]
    if len(parts) > 3 and parts[2] in TOP:
        return "/".join(parts[:2] + [TOP[parts[2]]] + parts[3:])
    return _apply_rules(old, EXTRA_RULES)


def read_redirects(text=None):
    if text is None:
        with open(ENGINE_INI, encoding=INI_ENCODING) as f:
            text = f.read()
    return re.findall(r'\+PackageRedirects=\(OldName="([^"]+)",NewName="([^"]+)"\)', text)


def disk_packages(game_folder):
    base = os.path.join(CONTENT, game_folder[len("/Game/"):])
    out = []
    for d, _, files in os.walk(base):
        for f in files:
            if f.endswith((".uasset", ".umap")):
                rel = os.path.relpath(os.path.join(d, f), CONTENT).replace(os.sep, "/")
                out.append("/Game/" + rel.rsplit(".", 1)[0])
    return sorted(out)


def world_partition_maps(pkgs):
    """Maps with an __ExternalActors__ folder (one file per actor): moved by Save As."""
    wp = []
    for p in pkgs:
        rel = p[len("/Game/"):]
        if os.path.isfile(os.path.join(CONTENT, rel + ".umap")) and \
                os.path.isdir(os.path.join(CONTENT, "__ExternalActors__", rel)):
            wp.append(p)
    return wp


def make_plan():
    """{current package: final package} for every package under /Game/Millionnaires, plus the problems."""
    olds = {}
    for old, new in read_redirects():
        olds.setdefault(new, []).append(old)
    plan, problems = {}, []
    for pkg in disk_packages(SRC):
        if _is_redirector_file(pkg) and os.path.exists(os.path.join(OUT, "plan_full.json")):
            continue  # already moved by an earlier run
        final = None
        # Prefer the old path in a numbered folder (two packages have two old names).
        for old in sorted(olds.get(pkg, []), key=lambda o: o.split("/")[2] not in TOP):
            final = final_of_old(old)
            if final:
                break
        if final is None:
            final = _apply_rules(pkg, NEW_RULES)
        if final is None:
            problems.append("no rule for " + pkg)
            continue
        plan[pkg] = final
    seen = {}
    for src, dst in plan.items():
        if dst in seen:
            problems.append("two packages go to %s: %s, %s" % (dst, seen[dst], src))
        seen[dst] = src
        rel = dst[len("/Game/"):]
        if os.path.exists(os.path.join(CONTENT, rel + ".uasset")) or os.path.exists(os.path.join(CONTENT, rel + ".umap")):
            problems.append("destination exists: " + dst)
    # Maps last, one by one: a map named by an editor setting makes rename_assets ask (and -unattended cancels).
    return plan, problems


def write_plan(plan, problems):
    os.makedirs(OUT, exist_ok=True)
    wp = world_partition_maps(list(plan))
    with open(os.path.join(OUT, "plan.json"), "w", encoding="utf-8") as f:
        json.dump({"moves": plan, "world_partition_maps": wp, "problems": problems}, f, indent=1, ensure_ascii=False)
    full = os.path.join(OUT, "plan_full.json")  # first complete plan: what --finalize-config needs
    if not os.path.exists(full):
        shutil.copy2(os.path.join(OUT, "plan.json"), full)
    tops = {}
    for dst in plan.values():
        t = dst.split("/")[2]
        tops[t] = tops.get(t, 0) + 1
    log("%d packages to move (%d World Partition maps), %d problems. By folder: %s. Plan: %s"
        % (len(plan), len(wp), len(problems), json.dumps(tops, sort_keys=True), os.path.join(OUT, "plan.json")))
    for p in problems:
        log("  ! " + p)
    return wp


# ---------------------------------------------------------------------------------------------- config

def _ini_files():
    files = [os.path.join(CONFIG, n) for n in os.listdir(CONFIG) if n.endswith(".ini")]
    for d, _, names in os.walk(SAVED_CONFIG):
        files += [os.path.join(d, n) for n in names if n.endswith(".ini")]
    return files


def prepare_config():
    backup = os.path.join(OUT, "config_backup")
    if os.path.isdir(backup):
        log("Backup already there (%s): not overwritten" % backup)
    else:
        for path in _ini_files():
            dst = os.path.join(backup, os.path.relpath(path, ROOT))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copy2(path, dst)
    blanked = {}
    key_re = re.compile(r"^(%s)=(.*/Game/.*)$" % "|".join(re.escape(k) for k in SETTING_KEYS))
    for path in _ini_files():
        with open(path, "rb") as f:
            raw = f.read()
        text = raw.decode(INI_ENCODING)
        lines = text.split("\n")
        changed = False
        for i, line in enumerate(lines):
            m = key_re.match(line.rstrip("\r"))
            if m and SRC in m.group(2):
                blanked.setdefault(os.path.relpath(path, ROOT), []).append([i, line])
                lines[i] = m.group(1) + "=" + ("\r" if line.endswith("\r") else "")
                changed = True
        if changed:
            with open(path, "wb") as f:
                f.write("\n".join(lines).encode(INI_ENCODING))
    with open(os.path.join(OUT, "blanked_settings.json"), "w", encoding="utf-8") as f:
        json.dump(blanked, f, indent=1, ensure_ascii=False)
    log("Blanked %d settings in %d files (backup in %s)" % (sum(len(v) for v in blanked.values()), len(blanked), backup))


def _load_moves():
    with open(os.path.join(OUT, "plan_full.json"), encoding="utf-8") as f:
        return json.load(f)["moves"]


def remap_text(text, moves):
    """Replaces every /Game/Millionnaires/... package path (and object paths built on it) by its final path.
    Folder paths with no package of their own fall back to the folder of their first package."""
    folder_map = {}
    for src, dst in sorted(moves.items()):
        sd, dd = src.rsplit("/", 1)[0], dst.rsplit("/", 1)[0]
        folder_map.setdefault(sd, dd)

    def repl(m):
        path = m.group(0)
        if path in moves:
            return moves[path]
        if path in folder_map:
            return folder_map[path]
        # Longest known package or folder prefix.
        best = None
        for table in (moves, folder_map):
            for src in table:
                if path.startswith(src + "/") and (best is None or len(src) > len(best[0])):
                    best = (src, table[src])
        if best:
            return best[1] + path[len(best[0]):]
        return path

    return re.sub(re.escape(SRC) + r"(?:/[A-Za-z0-9_\-à-ÿ]+)*", repl, text)


def finalize_config():
    moves = _load_moves()
    # 1. Settings blanked by --prepare-config come back, with new paths.
    blanked_path = os.path.join(OUT, "blanked_settings.json")
    blanked = json.load(open(blanked_path, encoding="utf-8")) if os.path.exists(blanked_path) else {}
    for rel, entries in blanked.items():
        path = os.path.join(ROOT, rel)
        text = open(path, "rb").read().decode(INI_ENCODING)
        lines = text.split("\n")
        for i, line in entries:
            key = line.split("=", 1)[0]
            if i < len(lines) and lines[i].rstrip("\r") == key + "=":
                lines[i] = line
            else:
                log("  ! %s line %d changed since --prepare-config, not restored: %s" % (rel, i + 1, line.strip()))
        with open(path, "wb") as f:
            f.write("\n".join(lines).encode(INI_ENCODING))
    os.replace(blanked_path, blanked_path + ".done") if os.path.exists(blanked_path) else None
    # 2. Every other mention of /Game/Millionnaires in the .ini files (except the redirects, rebuilt below).
    for path in _ini_files():
        raw = open(path, "rb").read()
        text = raw.decode(INI_ENCODING)
        if SRC not in text:
            continue
        if os.path.normcase(path) == os.path.normcase(ENGINE_INI):
            text = rebuild_redirects(text, moves)
        new = "\n".join(l if "PackageRedirects=" in l else remap_text(l, moves) for l in text.split("\n"))
        if new != raw.decode(INI_ENCODING):
            with open(path, "wb") as f:
                f.write(new.encode(INI_ENCODING))
            log("Updated " + os.path.relpath(path, ROOT))


def _redirector_finals(moves):
    """Packages of the plan that were already redirectors before the move: path -> final path of their target."""
    out = {}
    path = os.path.join(OUT, "redirector_targets.json")
    if os.path.exists(path):
        targets = json.load(open(path, encoding="utf-8"))
        for src, tgt in targets.items():
            seen = 0
            while tgt in targets and seen < 5:
                tgt, seen = targets[tgt], seen + 1
            out[src] = moves.get(tgt, tgt)
    return out


def rebuild_redirects(text, moves):
    """Every old path (pre-#65 and /Game/Millionnaires) -> its final path, once, no chains.
    The ClassRedirects of the same section are remapped too."""
    old_pairs = read_redirects(text)
    moves = dict(moves)
    moves.update(_redirector_finals(moves))
    pairs = []
    seen = set()
    for old, mid in old_pairs:
        final = moves.get(mid, mid if not mid.startswith(SRC + "/") else None)
        if final is None:
            log("  ! redirect target %s has no final path: kept as is" % mid)
            final = mid
        if old not in seen and old != final:
            pairs.append((old, final))
            seen.add(old)
    for src, dst in sorted(moves.items()):
        if src not in seen:
            pairs.append((src, dst))
            seen.add(src)
    finals = {d for _, d in pairs}
    chains = [o for o, _ in pairs if o in finals]
    if chains:
        log("  ! %d redirects start at a final path (chains): %s" % (len(chains), chains[:5]))
    lines = text.split("\n")
    out, inserted = [], False
    for line in lines:
        if "+PackageRedirects=(" in line:
            if not inserted:
                eol = "\r" if line.endswith("\r") else ""
                out += ['+PackageRedirects=(OldName="%s",NewName="%s")%s' % (o, n, eol) for o, n in pairs]
                inserted = True
            continue
        if "+ClassRedirects=(" in line and SRC in line:
            line = remap_text(line, moves)
        if line.startswith("; Content reorganization (2026-12-06)"):
            line = ("; Content layout (2026-12-06): our content lives in the numbered root folders (10-Arts, 20-Blueprints, "
                    "30-Game_Settings, 40-Levels, 50-UI, 60-Assets). Every path it ever had (before #65, and "
                    "/Game/Millionnaires/...) redirects straight to the current one." + ("\r" if line.endswith("\r") else ""))
        out.append(line)
    log("CoreRedirects: %d package redirects (was %d)" % (len(pairs), len(old_pairs)))
    return "\n".join(out)


def remap_text_files():
    """Paths in the repository's scripts and docs (not the assets)."""
    moves = _load_moves()
    targets = []
    for d in ("Content/Python", "Docs", "Plugins"):
        for base, dirs, files in os.walk(os.path.join(ROOT, d)):
            dirs[:] = [x for x in dirs if x not in ("Binaries", "Intermediate", "__pycache__", "captures")]
            targets += [os.path.join(base, f) for f in files if f.endswith((".py", ".md", ".json", ".txt"))]
    me = os.path.normcase(os.path.abspath(__file__))
    for path in targets:
        if os.path.normcase(path) in (me, os.path.normcase(os.path.join(ROOT, "Content/Python/reorganize_content.py"))):
            continue
        try:
            text = open(path, encoding="utf-8").read()
        except UnicodeDecodeError:
            continue
        if SRC not in text:
            continue
        new = remap_text(text, moves)
        if new != text:
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(new)
            log("Updated " + os.path.relpath(path, ROOT))


# ---------------------------------------------------------------------------------------------- editor

def _open_blank_map():
    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)


def _external_actor_count(pkg):
    folder = os.path.join(CONTENT, "__ExternalActors__", pkg[len("/Game/"):])
    return sum(len([f for f in files if f.endswith(".uasset")]) for _, _, files in os.walk(folder))


def move():
    eal = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    plan, problems = make_plan()
    wp = write_plan(plan, problems)
    if problems:
        log("Problems in the plan: nothing moved")
        return
    _open_blank_map()
    # 1. World Partition maps: Save As under the new path, then delete the old map and its actors.
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    for old in wp:
        new = plan[old]
        before = _external_actor_count(old)
        if not les.load_level(old):
            log("! could not load " + old)
            continue
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if not unreal.EditorLoadingAndSavingUtils.save_map(world, new):
            log("! Save As failed for " + old)
            continue
        after = _external_actor_count(new)
        _open_blank_map()
        log("WP map %s -> %s : %d -> %d external actors" % (old, new, before, after))
        if after >= before:
            eal.delete_asset(old)
        else:
            log("  ! actors missing, old map kept")
    # 2. Everything else with rename_assets (fixes loaded referencers, leaves redirectors).
    data = []
    for old, new in sorted(plan.items()):
        if old in wp:
            continue
        try:
            asset = eal.load_asset(old)
        except Exception as exc:  # e.g. an animation whose skeleton path does not resolve yet
            log("! could not load %s: %s" % (old, str(exc).splitlines()[0]))
            asset = None
        if not asset:
            log("! could not load %s (skipped)" % old)
            continue
        data.append(unreal.AssetRenameData(asset, new.rsplit("/", 1)[0], new.rsplit("/", 1)[1]))
    ok = 0
    for i in range(0, len(data), 40):
        batch = data[i:i + 40]
        if tools.rename_assets(batch):
            ok += len(batch)
        else:
            log("! batch %d..%d reported failures (see the Message Log)" % (i, i + len(batch)))
    log("rename_assets: %d / %d" % (ok, len(data)))
    for top in sorted(set(v.split("/")[2] for v in plan.values())):
        eal.save_directory("/Game/" + top, only_if_is_dirty=True, recursive=True)
    left = [p for p in disk_packages(SRC) if p in plan and not _is_redirector_file(p)]
    log("Packages still at their old path (not redirectors): %d %s" % (len(left), left[:10]))


def redirector_target(pkg):
    """Package an old redirector file points to (the other /Game path it names), or None."""
    rel = pkg[len("/Game/"):]
    for ext in (".uasset", ".umap"):
        path = os.path.join(CONTENT, rel + ext)
        if os.path.exists(path):
            names = set(re.findall(rb"/Game/[A-Za-z0-9_/\-]+", open(path, "rb").read()))
            names = {n.decode() for n in names} - {pkg}
            return sorted(names)[0] if names else None
    return None


def move_files():
    """Fallback, editor CLOSED: moves on disk the packages rename_assets could not take (old Blueprints
    whose parent class is gone make it crash). Their references resolve through the CoreRedirects
    that --finalize-config writes. Old redirector files are removed (their path is redirected to the
    final path of what they pointed to)."""
    import subprocess
    moves = _load_moves()
    moved, removed = 0, 0
    for src, dst in sorted(moves.items()):
        srel, drel = src[len("/Game/"):], dst[len("/Game/"):]
        for ext in (".uasset", ".umap"):
            a, b = os.path.join(CONTENT, srel + ext), os.path.join(CONTENT, drel + ext)
            if not os.path.exists(a):
                continue
            if _is_redirector_file(src):
                subprocess.run(["git", "rm", "-q", "--cached", "--ignore-unmatch", a], cwd=ROOT)
                os.remove(a)
                removed += 1
            elif not os.path.exists(b):
                os.makedirs(os.path.dirname(b), exist_ok=True)
                r = subprocess.run(["git", "mv", a, b], cwd=ROOT)
                if r.returncode != 0:
                    shutil.move(a, b)
                moved += 1
    log("Moved %d package files on disk, removed %d old redirector files" % (moved, removed))


def _is_redirector_file(pkg):
    path = os.path.join(CONTENT, pkg[len("/Game/"):])
    path = path + (".umap" if os.path.exists(path + ".umap") else ".uasset")
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError:
        return False
    return b"ObjectRedirector" in data


OWN_TOPS = tuple("/Game/" + t + "/" for t in TOP.values())


def _own_packages():
    out = []
    for t in TOP.values():
        if os.path.isdir(os.path.join(CONTENT, t)):
            out += disk_packages("/Game/" + t)
    return out


def _stale_packages():
    """Our packages whose file still contains an old path (pre-#65 numbered roots or /Game/Millionnaires)."""
    pats = [b"/Game/Millionnaires/"] + [("/Game/%s/" % o).encode() for o in TOP]
    stale = []
    for pkg in _own_packages():
        rel = pkg[len("/Game/"):]
        for ext in (".uasset", ".umap"):
            path = os.path.join(CONTENT, rel + ext)
            if os.path.exists(path):
                data = open(path, "rb").read()
                if any(p in data for p in pats):
                    stale.append(pkg)
    ext_root = os.path.join(CONTENT, "__ExternalActors__")
    for t in TOP.values():
        for d, _, files in os.walk(os.path.join(ext_root, t)):
            for f in files:
                if f.endswith(".uasset"):
                    data = open(os.path.join(d, f), "rb").read()
                    if any(p in data for p in pats):
                        rel = os.path.relpath(os.path.join(d, f), CONTENT).replace(os.sep, "/")
                        stale.append("/Game/" + rel.rsplit(".", 1)[0])
    return stale


def fixup():
    eal = unreal.EditorAssetLibrary
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.wait_for_completion()
    _open_blank_map()
    # 1. Re-save every package that still names an old path (the CoreRedirects resolve it on load).
    stale = _stale_packages()
    log("%d packages still name an old path: re-saving" % len(stale))
    saved = 0
    for i in range(0, len(stale), 100):
        pkgs = []
        for p in stale[i:i + 100]:
            pkg = unreal.load_package(p)
            if pkg:
                pkgs.append(pkg)
        if pkgs and unreal.EditorLoadingAndSavingUtils.save_packages(pkgs, False):
            saved += len(pkgs)
    log("Re-saved %d" % saved)
    # 2. Redirectors left under /Game/Millionnaires: delete (every referencer now names the final path).
    left = disk_packages(SRC)
    redirectors = [p for p in left if _is_redirector_file(p)]
    others = [p for p in left if p not in redirectors]
    for p in redirectors:
        if not eal.delete_asset(p):
            path = os.path.join(CONTENT, p[len("/Game/"):] + ".uasset")
            if os.path.exists(path):
                os.remove(path)
    log("Deleted %d redirectors; %d other packages still under %s: %s" % (len(redirectors), len(others), SRC, others[:10]))
    if not others and eal.does_directory_exist(SRC):
        eal.delete_directory(SRC)
    for sub in ("__ExternalActors__", "__ExternalObjects__"):
        d = os.path.join(CONTENT, sub, "Millionnaires")
        if os.path.isdir(d) and not any(files for _, _, files in os.walk(d)):
            shutil.rmtree(d)
    d = os.path.join(CONTENT, "Millionnaires")
    if os.path.isdir(d) and not any(files for _, _, files in os.walk(d)):
        shutil.rmtree(d)
    still = _stale_packages()
    log("After fixup, %d packages still name an old path: %s" % (len(still), still[:20]))


def verify():
    """Hard and soft references of our packages that point at nothing."""
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.wait_for_completion()
    opts = unreal.AssetRegistryDependencyOptions(True, True, True, True, False)
    missing = {}
    pkgs = _own_packages()
    exists_cache = {}

    def exists(dep):
        if dep not in exists_cache:
            if not dep.startswith("/Game/"):
                exists_cache[dep] = True
            else:
                rel = dep[len("/Game/"):]
                exists_cache[dep] = os.path.exists(os.path.join(CONTENT, rel + ".uasset")) or \
                    os.path.exists(os.path.join(CONTENT, rel + ".umap"))
        return exists_cache[dep]

    for p in pkgs:
        deps = registry.get_dependencies(unreal.Name(p), opts) or []
        bad = sorted({str(d) for d in deps if not exists(str(d))})
        if bad:
            missing[p] = bad
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "verify.json"), "w", encoding="utf-8") as f:
        json.dump({"packages": len(pkgs), "missing": missing}, f, indent=1, ensure_ascii=False)
    log("Verify: %d packages, %d with references to missing packages (Saved/RestoreNumbered/verify.json)"
        % (len(pkgs), len(missing)))
    for p, bad in sorted(missing.items())[:40]:
        log("  %s -> %s" % (p, ", ".join(bad[:4])))


def main():
    args = sys.argv[1:]
    if "--dry" in args or not args:
        plan, problems = make_plan()
        write_plan(plan, problems)
    if "--prepare-config" in args:
        prepare_config()
    if "--move" in args:
        move()
    if "--move-files" in args:
        move_files()
    if "--finalize-config" in args:
        finalize_config()
        remap_text_files()
    if "--fixup" in args:
        fixup()
    if "--verify" in args:
        verify()
    if unreal and os.environ.get("RN_QUIT") == "1":
        unreal.SystemLibrary.quit_editor()


main()
