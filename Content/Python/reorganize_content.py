"""Tidies the project's OWN content into /Game/Millionnaires/... (third-party packs stay where they are).

Unreal console:
    py reorganize_content.py --dry     writes the plan to Saved/Reorganize/plan.json, moves nothing
    py reorganize_content.py           moves, fixes up redirectors, updates Config/*.ini paths

Why packs stay at the root: moving a pack re-saves every one of its assets (gigabytes of git
churn without LFS) and breaks Fab updates, which install to a fixed folder. The root ends up as
"Millionnaires" (our game) + one folder per pack, which is the usual Unreal layout.

Moves go through AssetTools.rename_assets, which updates every referencer and leaves
redirectors; the script then fixes up the redirectors and deletes them. Name collisions at the
destination are reported and skipped (never overwritten).
"""
import json
import os
import re
import sys

import unreal

G = "/Game/Millionnaires"

# (source folder or asset, destination folder). Folders move with their sub-folders.
# Order matters: the first rule matching an asset wins, so specific rules come first.
RULES = [
    # --- Core: game instance, modes, controllers, input -------------------------------------
    ("/Game/02_Blueprints/BP_GameInstance", G + "/Core"),
    ("/Game/BP_MillionnairePlayerState", G + "/Core"),
    ("/Game/Variant_Shooter/Blueprints/BP_ShooterGameModeTest", G + "/Core"),
    ("/Game/03-Game_Settings/BP_MillionaireGM", G + "/Core"),
    ("/Game/03-Game_Settings/BP_MillionairePC", G + "/Core"),
    ("/Game/03-Game_Settings/BP_DispatchGM", G + "/Gameplay/Dispatch/Core"),
    ("/Game/03-Game_Settings/BP_GM_Dispatch", G + "/Gameplay/Dispatch/Core"),
    ("/Game/03-Game_Settings/Dispatch", G + "/Gameplay/Dispatch/Core"),
    ("/Game/03-Game_Settings/GM_LucieLevel", G + "/Sandbox/Core"),
    ("/Game/03-Game_Settings/Input", G + "/Core/Input"),
    ("/Game/03-Game_Settings/Data/DA_KeyIconMapping", G + "/Core/Input"),

    # --- Characters ------------------------------------------------------------------------
    ("/Game/02_Blueprints/Player/BP_MillionnairePlayerBase", G + "/Characters/Player"),
    ("/Game/02_Blueprints/Player", G + "/Sandbox/Player"),
    ("/Game/03-Game_Settings/Data/Characters", G + "/Characters/Data"),
    ("/Game/03-Game_Settings/Data/Player", G + "/Characters/Player/Data"),
    ("/Game/02_Blueprints/Ennemy/AI", G + "/Characters/Enemies/AI"),
    ("/Game/02_Blueprints/Ennemy/Test", G + "/Sandbox/Enemies"),
    ("/Game/02_Blueprints/Ennemy/BP_LightTest", G + "/Sandbox/Enemies"),
    ("/Game/02_Blueprints/Ennemy", G + "/Characters/Enemies"),
    ("/Game/AI_TEST", G + "/Characters/Enemies/MainEnemy"),
    ("/Game/02_Blueprints/AnimNotifies", G + "/Characters/AnimNotifies"),
    ("/Game/01-Arts/Meshes/Characters", G + "/Characters/Mannequins"),
    ("/Game/03-Game_Settings/Data/InteractAction", G + "/Characters/Enemies/Data"),

    # --- Gameplay features (one folder per plugin-backed feature) ---------------------------
    ("/Game/02_Blueprints/GameplayAbilitySystem", G + "/Gameplay/Abilities"),
    ("/Game/03-Game_Settings/Data/GameplayAbilitySystem", G + "/Gameplay/Abilities/Data"),
    ("/Game/02_Blueprints/Weapon/MyWeaponBase", G + "/Sandbox/Weapons"),
    ("/Game/02_Blueprints/Weapon/BP_MeleeWeaponTest", G + "/Sandbox/Weapons"),
    ("/Game/02_Blueprints/Weapon", G + "/Gameplay/Weapons"),
    ("/Game/03-Game_Settings/Data/Weapons", G + "/Gameplay/Weapons/Data"),
    ("/Game/Variant_Shooter/Anims", G + "/Gameplay/Weapons/Animations"),
    ("/Game/02_Blueprints/Items/BP_ItemsActor", G + "/Gameplay/Items"),
    ("/Game/02_Blueprints/BP_ItemsActor", G + "/Sandbox/Items"),  # older duplicate name
    ("/Game/BP_ItemContainer", G + "/Gameplay/Items"),
    ("/Game/03-Game_Settings/Data/Item", G + "/Gameplay/Items/Data"),
    ("/Game/02_Blueprints/Interactable", G + "/Gameplay/Interactables"),
    ("/Game/02_Blueprints/TraversalSystem", G + "/Gameplay/Traversal"),
    ("/Game/02_Blueprints/MyLadderActor", G + "/Gameplay/Traversal"),
    ("/Game/MyClassicTraversalActor", G + "/Gameplay/Traversal"),
    ("/Game/02_Blueprints/Quest", G + "/Gameplay/Quests"),
    ("/Game/02_Blueprints/Dispatch", G + "/Gameplay/Dispatch"),
    ("/Game/02_Blueprints/Context", G + "/Gameplay/Context"),
    ("/Game/03-Game_Settings/Data/Missions", G + "/Gameplay/Missions"),
    ("/Game/02_Blueprints/DayNightCycle", G + "/World/DayNight"),

    # --- World: ship systems (lights, doors, elevators, metro, speakers) --------------------
    ("/Game/02_Blueprints/ProceduralMap/Lights/BP_LightTest", G + "/Sandbox/Lights"),
    ("/Game/02_Blueprints/ProceduralMap/Lights/BP_LightTest1", G + "/Sandbox/Lights"),
    ("/Game/02_Blueprints/ProceduralMap/Lights", G + "/World/Lights"),
    ("/Game/03-Game_Settings/Data/ProceduralMap/Lights", G + "/World/Lights/Configs"),
    ("/Game/02_Blueprints/MyLightBaseComponent", G + "/World/Lights"),
    ("/Game/02_Blueprints/ProceduralMap/BP_Elevator", G + "/World/Elevators"),
    ("/Game/02_Blueprints/ProceduralMap/BP_ElevatorMini", G + "/World/Elevators"),
    ("/Game/02_Blueprints/ProceduralMap/Transitions", G + "/World/Doors"),
    ("/Game/02_Blueprints/ProceduralMap/BP_ShortcutSpline", G + "/World/Shortcuts"),
    ("/Game/02_Blueprints/ProceduralMap/BP_ShortcutSpline1", G + "/World/Shortcuts"),
    ("/Game/02_Blueprints/ProceduralMap/Train", G + "/World/Metro"),
    ("/Game/BP_MetroStation", G + "/World/Metro"),
    ("/Game/BP_TrainSignal", G + "/World/Metro"),
    ("/Game/WBP_TrainStationSignal", G + "/World/Metro"),
    ("/Game/BP_Speaker", G + "/World/Speakers"),
    ("/Game/NewSoundEffectSourcePreset", G + "/World/Speakers"),
    ("/Game/NewSoundEffectSourcePreset1", G + "/World/Speakers"),
    ("/Game/NewSoundEffectSourcePresetChain", G + "/World/Speakers"),
    ("/Game/02_Blueprints/BP_ShipScreen", G + "/World/ControlRoom"),
    ("/Game/02_Blueprints/ProceduralMap/BP_3dMinimap", G + "/World/ControlRoom"),
    ("/Game/02_Blueprints/ProceduralMap", G + "/Sandbox/ProceduralMap_Old"),
    ("/Game/03-Game_Settings/Data/ProceduralMap", G + "/Sandbox/ProceduralMap_Old/Data"),

    # --- UI --------------------------------------------------------------------------------
    ("/Game/05-UI", G + "/UI"),
    ("/Game/WBP_ContainerWidgetBase", G + "/UI/Inventory"),
    ("/Game/WBP_ContainerWidgetSlot", G + "/UI/Inventory"),
    ("/Game/WBP_DialogueChoiceButton", G + "/UI/Dialogue"),
    ("/Game/WBP_DialogueTest", G + "/UI/Dialogue"),
    ("/Game/WBP_JournalEntry", G + "/UI/Quests"),
    ("/Game/WBP_QuestJournal", G + "/UI/Quests"),

    # --- Art (our own, not packs) ------------------------------------------------------------
    ("/Game/01-Arts/Meshes", G + "/Art/Meshes"),
    ("/Game/01-Arts/Materials", G + "/Art/Materials"),
    ("/Game/01-Arts/Textures", G + "/Art/Textures"),
    ("/Game/01-Arts/Audio", G + "/Art/Audio"),
    ("/Game/01-Arts/FX", G + "/Art/FX"),
    ("/Game/apexbeats-dew-252228", G + "/Art/Audio/Music"),
    ("/Game/freesound_community-030320_victoria-train-station-announcement-and-ambience-74226", G + "/Art/Audio/Announcements"),

    # --- Maps ------------------------------------------------------------------------------
    ("/Game/04-Levels/DataLayers", G + "/Maps/DataLayers"),
    ("/Game/04-Levels/RoomBuilder", G + "/Maps/RoomBuilder"),
    ("/Game/04-Levels/Testing", G + "/Maps/Sandbox"),
    ("/Game/FirstPerson", G + "/Maps/Sandbox/FirstPerson"),

    # --- Sandbox: tests and leftovers, to sort or delete later -------------------------------
    ("/Game/03-Game_Settings/Data/GameplaySequence", G + "/Sandbox/Data"),
    ("/Game/02_Blueprints/BP_GlobalSaveTest", G + "/Sandbox"),
    ("/Game/02_Blueprints/S_IncrementTest", G + "/Sandbox"),
    ("/Game/DA_ChallengeDa", G + "/Sandbox/Data"),
    ("/Game/DA_InputChallengeTest", G + "/Sandbox/Data"),
    ("/Game/DA_ItemTest", G + "/Sandbox/Data"),
    ("/Game/DA_ItemTest1", G + "/Sandbox/Data"),
    ("/Game/DA_TestDialogue", G + "/Sandbox/Data"),
    ("/Game/DA_TestQiest", G + "/Sandbox/Data"),
    ("/Game/NewDataAsset", G + "/Sandbox/Data"),
    ("/Game/Lights", G + "/Sandbox"),
    ("/Game/MyWeaponBase", G + "/Sandbox/Weapons/RootLeftover"),  # same name as 02_Blueprints/Weapon/MyWeaponBase
    ("/Game/TrainTest", G + "/Sandbox/Metro"),
    ("/Game/TrainTest1", G + "/Sandbox/Metro"),
    ("/Game/TrainTest2", G + "/Sandbox/Metro"),
    ("/Game/WagonTest", G + "/Sandbox/Metro"),

    # --- Our tracked copies of a few Galaxy door meshes (the Galaxy pack itself is git-ignored at
    # /Game/Galaxy: moving these into it would drop them from git for everyone else).
    ("/Game/06-Assets/Galaxy", G + "/Art/Meshes/GalaxyDoors"),
]

# Folders emptied by the moves, deleted at the end if nothing is left in them.
OLD_ROOTS = ["/Game/01-Arts", "/Game/02_Blueprints", "/Game/03-Game_Settings", "/Game/04-Levels",
             "/Game/05-UI", "/Game/06-Assets", "/Game/AI_TEST", "/Game/FirstPerson", "/Game/Variant_Shooter"]

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("[Reorganize] " + msg)


def package_of(asset_path):
    """'/Game/A/B.B' or '/Game/A/B' -> '/Game/A/B'."""
    return asset_path.split(".")[0]


def plan_moves():
    moves = []  # (old package, new folder, name)
    taken = set()
    seen = set()
    for src, dst in RULES:
        if eal.does_directory_exist(src) and not eal.does_asset_exist(src):
            assets = [package_of(a) for a in eal.list_assets(src, recursive=True, include_folder=False)]
            for pkg in assets:
                if pkg in seen:
                    continue
                rel = os.path.dirname(pkg)[len(src):]
                moves.append((pkg, dst + rel, os.path.basename(pkg)))
                seen.add(pkg)
        elif eal.does_asset_exist(src):
            pkg = package_of(src)
            if pkg not in seen:
                moves.append((pkg, dst, os.path.basename(pkg)))
                seen.add(pkg)
        else:
            log("Rule source missing (skipped): %s" % src)
    plan, conflicts = [], []
    for old, folder, name in moves:
        new = folder + "/" + name
        if new in taken or (eal.does_asset_exist(new) and new != old):
            conflicts.append({"from": old, "to": new})
            continue
        taken.add(new)
        plan.append({"from": old, "to": new})
    return plan, conflicts


def open_blank_map():
    # Never rename a level that is open in the editor.
    try:
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    except Exception as exc:  # older API names
        log("Could not open a blank map first: %s" % exc)


def do_moves(plan):
    data = []
    for move in plan:
        asset = eal.load_asset(move["from"])
        if not asset:
            log("Could not load %s (skipped)" % move["from"])
            continue
        data.append(unreal.AssetRenameData(asset, os.path.dirname(move["to"]), os.path.basename(move["to"])))
    # Batches keep the editor responsive and limit the damage of one bad asset.
    ok = 0
    for i in range(0, len(data), 200):
        batch = data[i:i + 200]
        if tools.rename_assets(batch):
            ok += len(batch)
        else:
            log("A batch reported failures (assets %d..%d): see the Message Log" % (i, i + len(batch)))
    log("Moved %d / %d assets" % (ok, len(data)))


def fix_redirectors():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/CoreUObject", "ObjectRedirector")],
                          package_paths=["/Game"], recursive_paths=True)
    found = registry.get_assets(flt)
    redirectors = [a.get_asset() for a in found]
    redirectors = [r for r in redirectors if r]
    if redirectors:
        tools.fixup_referencers(redirectors)
    log("Fixed up %d redirectors" % len(redirectors))


def delete_empty_folders():
    for root in OLD_ROOTS:
        if eal.does_directory_exist(root) and not eal.list_assets(root, recursive=True, include_folder=False):
            eal.delete_directory(root)
            log("Deleted empty %s" % root)


def update_ini(plan):
    config_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_config_dir())
    mapping = {m["from"]: m["to"] for m in plan}
    for name in os.listdir(config_dir):
        if not name.endswith(".ini"):
            continue
        path = os.path.join(config_dir, name)
        with open(path, "r", encoding="utf-8-sig") as f:
            text = f.read()
        changed = text

        def repl(match):
            pkg = match.group(1)
            return mapping.get(pkg, pkg) + match.group(2)

        # /Game/Pkg/Path.Object (+ optional _C) -> keep the object part, swap the package.
        changed = re.sub(r"(/Game/[A-Za-z0-9_\-/]+)(\.[A-Za-z0-9_\-]+)", repl, changed)
        if changed != text:
            with open(path, "w", encoding="utf-8") as f:
                f.write(changed)
            log("Updated paths in Config/%s" % name)


def main():
    dry = "--dry" in sys.argv
    # The plan reads the asset registry: in a commandlet or right after startup it may still be scanning.
    unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    plan, conflicts = plan_moves()
    out_dir = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Reorganize")
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "plan.json"), "w", encoding="utf-8") as f:
        json.dump({"moves": plan, "conflicts": conflicts}, f, indent=1)
    log("%d moves planned, %d conflicts (skipped). Plan: Saved/Reorganize/plan.json" % (len(plan), len(conflicts)))
    if dry:
        return
    open_blank_map()
    do_moves(plan)
    fix_redirectors()
    unreal.EditorAssetLibrary.save_directory("/Game/Millionnaires", only_if_is_dirty=True, recursive=True)
    delete_empty_folders()
    update_ini(plan)
    log("Done. Restart the editor, then check the Message Log for broken references.")


main()
