"""Unreal: py fix_missing_components.py [--dry]

Removes, from a fixed list of Blueprints, the components whose native class no longer exists
(deleted in the refactors): BPC_AbilityHandlerComponent (AbilityHandlerComponentBase) on the
enemies, AnimationComponent (WeaponAnimationHandlerComponent) on the old weapon Blueprints,
Consumable / Drop / QuestManager components on the template BP_FirstPersonCharacter.
Unreal already drops a construction-script node whose class is gone when it loads the Blueprint,
but the saved package (and its class default object) keeps the dead subobject until the Blueprint
is compiled and saved again: this script removes any node still listed, then compiles and saves
each Blueprint. Output: [fixcomp] lines.
"""
import sys

import unreal

DRY = "--dry" in sys.argv

TARGETS = {
    "/Game/Millionnaires/Characters/Enemies/BP_BaseEnemy": ["BPC_AbilityHandlerComponent"],
    "/Game/Millionnaires/Characters/Enemies/BP_PsychistEnemy": ["BPC_AbilityHandlerComponent"],
    "/Game/Millionnaires/Characters/Enemies/BP_LightInvisibleEnemy": ["BPC_AbilityHandlerComponent"],
    "/Game/Millionnaires/Characters/Enemies/BP_LightInvisibleEnemy1": ["BPC_AbilityHandlerComponent"],
    "/Game/Millionnaires/Characters/Enemies/BP_Creature": ["BPC_AbilityHandlerComponent"],
    "/Game/Millionnaires/Sandbox/Enemies/Test": ["BPC_AbilityHandlerComponent"],
    "/Game/Millionnaires/Gameplay/Weapons/BP_WeaponBase1": ["AnimationComponent"],
    "/Game/Millionnaires/Gameplay/Weapons/BP_WeaponBase2": ["AnimationComponent"],
    "/Game/Millionnaires/Maps/Sandbox/FirstPerson/Blueprints/BP_FirstPersonCharacter": [
        "ConsumableComponent", "DropComponent", "QuestManagerComponent"],
}

SDL = unreal.SubobjectDataBlueprintFunctionLibrary


def log(msg):
    unreal.log_warning("[fixcomp] " + msg)


def fix(path, names):
    bp = unreal.load_asset(path)
    if bp is None:
        log("! not found " + path)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    root = handles[0]
    removed = 0
    for handle in handles:
        data = SDL.get_data(handle)
        var = str(SDL.get_variable_name(data))
        obj = SDL.get_associated_object(data)
        cls = obj.get_class().get_name() if obj else "None"
        if var in names or (obj is None and handle != root):
            log("%s: component %s (class %s) -> %s" % (path, var, cls, "would remove" if DRY else "remove"))
            if not DRY:
                n = subsystem.delete_subobject(root, handle, bp)
                removed += n
    if removed == 0 and not DRY:
        log("%s: no dead node listed (already dropped at load)" % path)
    if not DRY:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
        log("%s: compiled and saved (%d removed)" % (path, removed))


for p, n in TARGETS.items():
    try:
        fix(p, n)
    except Exception as error:
        log("! %s failed: %s" % (p, error))
