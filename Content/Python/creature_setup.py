"""Unreal console: py creature_setup.py [--dry]

Creates the creature content that goes with the CreatureAI plugin. Every step is independent and
never overwrites an existing asset (delete one to have it rebuilt). Summary in the Output Log
(category LogPython).

Steps
 1. Archetypes (data assets) in /Game/20-Blueprints/Ennemy/Creatures:
      DA_Creature_Lightbound  "Le Fige"     frozen by light, fast in the dark
      DA_Creature_Stalker     "Le Rodeur"   elite: hides when seen, flanks through the shadows
      DA_Creature_Listener    "L'Aveugle"   blind, hunts by sound
      DA_Creature_Mimic       "L'Echo"      lures with sounds (fill its Lure sounds by hand)
      DA_Creature_Signature   "La Chose"    rare: moves only when nobody looks at it
 2. One creature Blueprint per archetype, duplicated from BP_MainEnemy (mesh, animation), with a
    Creature component set to the archetype and the AI controller CreatureAIController.
 3. Player: adds a Noise Emitter component (footsteps heard by the creatures).

Then: drop the creatures in a level with a navmesh, optionally a Creature Territory Volume for
each, set the console variable creature.Debug 1 and lightsense.Debug 1 to watch them think.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

CREATURE_DIR = "/Game/20-Blueprints/Ennemy/Creatures"
SOURCE_PAWN = "/Game/20-Blueprints/Ennemy/MainEnemy/BP_MainEnemy"
PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"

report = []


def log(msg):
    unreal.log("[creatures] " + msg)
    report.append(msg)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return None


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    tags = [t for t in (make_tag(n) for n in names) if t]
    if not tags:
        return container
    try:
        text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
        if container.import_text(text):
            return container
    except Exception:
        pass
    log("  ! could not build tag container %s: set it by hand" % ", ".join(names))
    return unreal.GameplayTagContainer()


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def set_props(obj, props):
    for key, value in props.items():
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            log("  ! %s.%s: %s" % (obj.get_class().get_name(), key, exc))


def struct(obj, name, props):
    value = obj.get_editor_property(name)
    set_props(value, props)
    obj.set_editor_property(name, value)


def behavior(outer, cls_name, props=None, required=(), blocked=()):
    cls = getattr(unreal, cls_name, None)
    if cls is None:
        log("  ! behaviour class %s missing (plugin not compiled?)" % cls_name)
        return None
    b = unreal.new_object(cls, outer=outer)
    set_props(b, props or {})
    if required:
        b.set_editor_property("required_state_tags", tag_container(*required))
    if blocked:
        b.set_editor_property("blocked_by_state_tags", tag_container(*blocked))
    return b


EMBOLDENED = "Creature.State.Emboldened"


def build_lightbound(a):
    struct(a, "senses", {"tracking": unreal.CreatureTracking.SENSE, "omniscient_radius": 2500.0,
                         "use_sight": False, "use_hearing": True, "hearing_range": 2000.0,
                         "notice_illuminance": 0.25, "notice_distance_in_dark": 250.0})
    struct(a, "speeds", {"sneak": 150.0, "walk": 300.0, "run": 650.0, "sprint": 800.0})
    struct(a, "attack", {"range": 170.0, "damage": 35.0, "windup_time": 0.35, "recovery_time": 1.0, "cooldown": 2.0})
    return [
        behavior(a, "CreatureBehavior_FreezeInLight", {"freeze_illuminance": 0.25, "unfreeze_illuminance": 0.15}),
        behavior(a, "CreatureBehavior_Attack"),
        behavior(a, "CreatureBehavior_Hunt", {"speed": unreal.CreatureSpeed.RUN, "sprint_aggression": 0.6}),
        behavior(a, "CreatureBehavior_Wander", {"prefer_dark": True}),
    ]


def build_stalker(a):
    struct(a, "senses", {"tracking": unreal.CreatureTracking.SENSE, "omniscient_radius": 4000.0,
                         "use_sight": True, "sight_radius": 2500.0, "sight_needs_light": True,
                         "hearing_range": 2500.0, "notice_illuminance": 0.25,
                         "notice_distance_in_dark": 300.0, "max_notice_distance": 3500.0})
    struct(a, "speeds", {"sneak": 110.0, "walk": 200.0, "run": 500.0, "sprint": 700.0})
    struct(a, "attack", {"range": 180.0, "damage": 40.0, "windup_time": 0.5, "recovery_time": 1.4, "cooldown": 4.0})
    attack = behavior(a, "CreatureBehavior_Attack", required=(EMBOLDENED,))
    if attack:
        attack.set_editor_property("states_cleared_after_hit", tag_container(EMBOLDENED))
    return [
        behavior(a, "CreatureBehavior_RetreatWhenSeen", {"stare_time_range": unreal.Vector2D(0.4, 1.8)}, blocked=(EMBOLDENED,)),
        attack,
        behavior(a, "CreatureBehavior_Hunt", {"speed": unreal.CreatureSpeed.SPRINT}, required=(EMBOLDENED,)),
        behavior(a, "CreatureBehavior_Flank", {"mood_jitter": 0.3, "sightings_before_emboldened": 4}, blocked=(EMBOLDENED,)),
        behavior(a, "CreatureBehavior_Watch", {"mood_jitter": 0.5}, blocked=(EMBOLDENED,)),
        behavior(a, "CreatureBehavior_DisturbLights"),
        behavior(a, "CreatureBehavior_Wander", {"speed": unreal.CreatureSpeed.SNEAK}),
    ]


def build_listener(a):
    # Blind: it only "feels" the player at touching distance, the rest is sound.
    struct(a, "senses", {"tracking": unreal.CreatureTracking.SENSE, "omniscient_radius": 250.0,
                         "use_sight": False, "use_hearing": True, "hearing_range": 2500.0, "memory_duration": 6.0})
    struct(a, "speeds", {"sneak": 120.0, "walk": 180.0, "run": 520.0, "sprint": 650.0})
    struct(a, "attack", {"range": 160.0, "damage": 30.0, "windup_time": 0.3})
    return [
        behavior(a, "CreatureBehavior_Attack"),
        behavior(a, "CreatureBehavior_InvestigateNoise", {"run_loudness": 0.6}),
        behavior(a, "CreatureBehavior_Wander", {"speed": unreal.CreatureSpeed.SNEAK, "prefer_dark": False}),
    ]


def build_mimic(a):
    struct(a, "senses", {"tracking": unreal.CreatureTracking.SENSE, "omniscient_radius": 3000.0,
                         "use_sight": True, "sight_needs_light": True})
    struct(a, "speeds", {"sneak": 150.0, "walk": 250.0, "run": 550.0, "sprint": 700.0})
    attack = behavior(a, "CreatureBehavior_Attack", required=(EMBOLDENED,))
    if attack:
        attack.set_editor_property("states_cleared_after_hit", tag_container(EMBOLDENED))
    return [
        behavior(a, "CreatureBehavior_RetreatWhenSeen", {"stare_time_range": unreal.Vector2D(0.0, 0.3), "speed": unreal.CreatureSpeed.RUN, "back_away": False}, blocked=(EMBOLDENED,)),
        attack,
        behavior(a, "CreatureBehavior_Lure"),
        # CreatureIntercomBridge: calls the control room with a stolen voice (missing = plugin off).
        behavior(a, "CreatureBehavior_FakeCall"),
        behavior(a, "CreatureBehavior_Flank", {"sightings_before_emboldened": 2, "reveal_distance": 700.0}, blocked=(EMBOLDENED,)),
        behavior(a, "CreatureBehavior_Wander", {"speed": unreal.CreatureSpeed.SNEAK}),
    ]


def build_signature(a):
    # Light does not stop it; only being looked at does.
    struct(a, "senses", {"tracking": unreal.CreatureTracking.OMNISCIENT, "use_sight": True,
                         "notice_illuminance": 0.15, "notice_distance_in_dark": 400.0})
    struct(a, "speeds", {"sneak": 200.0, "walk": 350.0, "run": 750.0, "sprint": 950.0})
    struct(a, "attack", {"range": 190.0, "damage": 60.0, "windup_time": 0.25, "cooldown": 5.0})
    a.set_editor_property("territorial", False)
    return [
        behavior(a, "CreatureBehavior_FreezeInLight", {"freeze_illuminance": 100000.0, "unfreeze_illuminance": 100000.0, "also_freeze_when_seen": True}),
        behavior(a, "CreatureBehavior_Attack"),
        behavior(a, "CreatureBehavior_Hunt", {"speed": unreal.CreatureSpeed.RUN}),
        behavior(a, "CreatureBehavior_DisturbLights", {"radius": 1500.0, "interval_range": unreal.Vector2D(4.0, 9.0)}),
    ]


ARCHETYPES = [
    ("DA_Creature_Lightbound", "Le Fige", "Creature.Archetype.Lightbound", build_lightbound),
    ("DA_Creature_Stalker", "Le Rodeur", "Creature.Archetype.Stalker", build_stalker),
    ("DA_Creature_Listener", "L'Aveugle", "Creature.Archetype.Listener", build_listener),
    ("DA_Creature_Mimic", "L'Echo", "Creature.Archetype.Mimic", build_mimic),
    ("DA_Creature_Signature", "La Chose", "Creature.Archetype.Signature", build_signature),
]


def ensure_archetypes():
    if getattr(unreal, "CreatureArchetype", None) is None:
        log("! CreatureArchetype class not found: compile the project with the CreatureAI plugin first")
        return {}
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    result = {}
    for asset_name, display, tag, build in ARCHETYPES:
        path = CREATURE_DIR + "/" + asset_name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            log("%s already exists, kept as is" % asset_name)
            result[asset_name] = unreal.load_asset(path)
            continue
        if DRY:
            log("would create " + path)
            continue
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.CreatureArchetype)
        asset = tools.create_asset(asset_name, CREATURE_DIR, unreal.CreatureArchetype, factory)
        asset.set_editor_property("display_name", game_text.text(display))
        archetype_tag = make_tag(tag)
        if archetype_tag:
            asset.set_editor_property("archetype_tag", archetype_tag)
        behaviors = [b for b in build(asset) if b]
        asset.set_editor_property("behaviors", behaviors)
        save(path)
        log("created %s (%s, %d behaviours)" % (asset_name, display, len(behaviors)))
        result[asset_name] = asset
    return result


def find_component_template(subsystem, handles, cls):
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj and obj.get_class() == cls.static_class():
            return obj
    return None


def ensure_creature_blueprints(archetypes):
    if not unreal.EditorAssetLibrary.does_asset_exist(SOURCE_PAWN):
        log("! %s not found: create the creature Blueprints by hand (any character + Creature component)" % SOURCE_PAWN)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    for asset_name, archetype in archetypes.items():
        bp_name = asset_name.replace("DA_Creature_", "BP_Creature_")
        path = CREATURE_DIR + "/" + bp_name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            log("%s already exists, kept as is" % bp_name)
            continue
        if DRY:
            log("would create " + path)
            continue
        bp = unreal.EditorAssetLibrary.duplicate_asset(SOURCE_PAWN, path)
        if bp is None:
            log("! could not duplicate %s" % SOURCE_PAWN)
            continue
        handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
        comp = find_component_template(subsystem, handles, unreal.CreatureComponent)
        if comp is None:
            params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=unreal.CreatureComponent, blueprint_context=bp)
            handle, fail = subsystem.add_new_subobject(params)
            if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
                log("! %s: could not add the Creature component: %s" % (bp_name, fail))
                continue
            subsystem.rename_subobject(handle, unreal.Text("Creature"))
            data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
            comp = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        comp.set_editor_property("archetype", archetype)

        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        cdo = unreal.get_default_object(bp.generated_class())
        set_props(cdo, {"ai_controller_class": unreal.CreatureAIController.static_class(),
                        "auto_possess_ai": unreal.AutoPossessAI.PLACED_IN_WORLD_OR_SPAWNED})
        try:
            cdo.set_editor_property("behavior_tree", None)  # the brain drives it
        except Exception:
            pass
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        save(path)
        log("created %s (Creature component -> %s, controller CreatureAIController)" % (bp_name, asset_name))


def ensure_player_noise():
    bp = unreal.load_asset(PLAYER_BP)
    cls = getattr(unreal, "NoiseEmitterComponent", None)
    if bp is None or cls is None:
        log("! player Blueprint or NoiseEmitterComponent not found")
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    if find_component_template(subsystem, handles, cls):
        log("player already has a Noise Emitter, kept as is")
        return
    if DRY:
        log("would add a Noise Emitter to the player")
        return
    params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
    handle, fail = subsystem.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        log("! could not add the Noise Emitter: %s" % fail)
        return
    subsystem.rename_subobject(handle, unreal.Text("NoiseEmitter"))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(PLAYER_BP)
    log("player: Noise Emitter added (footsteps heard by creatures)")


def main():
    for step in (lambda: ensure_creature_blueprints(ensure_archetypes()), ensure_player_noise):
        try:
            step()
        except Exception as exc:
            log("! step failed: %s" % exc)
    unreal.log("[creatures] ===== summary =====")
    for line in report:
        unreal.log("[creatures] " + line)


main()
