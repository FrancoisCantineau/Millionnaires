"""Unreal console: py player_recovery_setup.py [--dry]

Sets up the player for the crew relay (PlayerRecovery and its bridges). Every step is independent
and never overwrites what exists. Summary in the Output Log (category LogPython).

Steps, on BP_MillionnairePlayerBase
 1. Health: without a character definition (Data Character) the player has no health and cannot die.
    If it is empty, creates D_CharacterDef_Officer (100 health, base stats effect, death ability) and sets it.
 2. Adds the missing components: Death Handler, Crew Member, Body Carrier, Recovery, Lootable Body,
    Persistent Actor (key "Player"), Inventory Save.
 3. Death Handler: DeathRagdoll then "Crew Relay or Wake Up" in its behaviours.

Nothing is placed in levels. By hand: a Recovery Point on each infirmary bed (Accepts Bodies on),
a Crew Relay Start at the control room door. See Docs/Releve/README.md.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"

CHARACTER_DIR = "/Game/30-Game_Settings/Data/Characters"
CHARACTER_NAME = "D_CharacterDef_Officer"
GE_BASE_STATS = "/Game/20-Blueprints/GameplayAbilitySystem/Effects/GE_BaseStats"
GA_DEATH = "/Game/20-Blueprints/GameplayAbilitySystem/Abilities/Attacks/GA_Death"

# (class, component name, plugin)
COMPONENTS = [
    ("DeathHandlerComponent", "DeathHandler", "CombatCore"),
    ("CrewMemberComponent", "CrewMember", "PlayerRecovery"),
    ("BodyCarrierComponent", "BodyCarrier", "PlayerRecovery"),
    ("RecoveryComponent", "Recovery", "PlayerRecovery"),
    ("LootableBodyComponent", "LootableBody", "LootSystem"),
    ("PersistentActorComponent", "PersistentActor", "SaveFramework"),
    ("InventorySaveComponent", "InventorySave", "InventorySaveBridge"),
]

report = []


def log(msg):
    unreal.log("[relay] " + msg)
    report.append(msg)


def find_component_template(handles, cls):
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj and obj.get_class().is_child_of(cls):
            return obj
    return None


def gather(bp):
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    return subsystem, subsystem.k2_gather_subobject_data_for_blueprint(bp)


def ensure_components(bp):
    log("Player components")
    changed = False
    for (class_name, component_name, plugin) in COMPONENTS:
        cls = getattr(unreal, class_name, None)
        if cls is None:
            log("! %s missing (plugin %s off or not compiled?)" % (class_name, plugin))
            continue
        subsystem, handles = gather(bp)
        if find_component_template(handles, cls.static_class()):
            log("  %s already there, kept as is" % component_name)
            continue
        if DRY:
            log("  would add %s" % component_name)
            continue
        params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
        handle, fail = subsystem.add_new_subobject(params)
        if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
            log("! could not add %s: %s" % (component_name, fail))
            continue
        subsystem.rename_subobject(handle, unreal.Text(component_name))
        log("  %s added" % component_name)
        changed = True
    return changed


def ensure_health(bp):
    log("Health")
    defaults = unreal.get_default_object(bp.generated_class())
    current = defaults.get_editor_property("DataCharacter")
    if current:
        log("  character definition already set (%s), kept as is" % current.get_name())
        return False
    if DRY:
        log("  would create %s and set it" % CHARACTER_NAME)
        return False
    path = "%s/%s" % (CHARACTER_DIR, CHARACTER_NAME)
    asset = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if asset is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.CharacterDefinition)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(CHARACTER_NAME, CHARACTER_DIR, unreal.CharacterDefinition, factory)
        asset.set_editor_property("CharacterId", unreal.Name("Officer"))
        asset.set_editor_property("DisplayName", game_text.text("L'Officier"))
        asset.set_editor_property("MaxHealth", 100.0)
        asset.set_editor_property("InitAttributesEffect", unreal.EditorAssetLibrary.load_blueprint_class(GE_BASE_STATS))
        death = unreal.AbilityInfosStruct()
        death.set_editor_property("Ability", unreal.EditorAssetLibrary.load_blueprint_class(GA_DEATH))
        asset.set_editor_property("Abilities", [death])
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
        log("  created %s" % path)
    defaults.set_editor_property("DataCharacter", asset)
    log("  character definition set on the player")
    return True


def ensure_death_behaviours(bp):
    log("Death")
    handler_class = getattr(unreal, "DeathHandlerComponent", None)
    ragdoll = getattr(unreal, "DeathRagdoll", None)
    relay = getattr(unreal, "DeathBehaviorRecover", None)
    if handler_class is None or relay is None:
        log("! DeathHandlerComponent or DeathBehaviorRecover missing (plugins CombatCore, RecoveryCombat)")
        return False
    _, handles = gather(bp)
    handler = find_component_template(handles, handler_class.static_class())
    if handler is None:
        log("! no Death Handler component on the player: add it, then run this script again")
        return False
    behaviours = [b for b in handler.get_editor_property("BehaviourClasses") if b]

    def has(cls):
        return any(unreal.MathLibrary.class_is_child_of(b, cls.static_class()) for b in behaviours)

    changed = False
    if ragdoll and not has(ragdoll):
        behaviours.insert(0, ragdoll.static_class())
        changed = True
    if not has(relay):
        behaviours.append(relay.static_class())
        changed = True
    if not changed:
        log("  behaviours already set")
        return False
    if DRY:
        log("  would set the behaviours: %s" % ", ".join(b.get_name() for b in behaviours))
        return False
    handler.set_editor_property("BehaviourClasses", behaviours)
    log("  behaviours: %s" % ", ".join(b.get_name() for b in behaviours))
    return True


def main():
    bp = unreal.load_asset(PLAYER_BP)
    if bp is None:
        log("! %s not found" % PLAYER_BP)
        return
    changed = False
    for step in (ensure_health, ensure_components, ensure_death_behaviours):
        try:
            changed = step(bp) or changed
        except Exception as error:  # keep going, report at the end
            log("! step %s failed: %s" % (step.__name__, error))
    if changed and not DRY:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        unreal.EditorAssetLibrary.save_asset(PLAYER_BP, only_if_is_dirty=False)


main()

unreal.log("[relay] ---- summary ----")
for line in report:
    unreal.log("[relay] " + line)
