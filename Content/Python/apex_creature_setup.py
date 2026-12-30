"""Unreal console: py apex_creature_setup.py [--dry]

Creates the content of La Veilleuse, the ship's signature creature (ApexCreature plugin and its
bridges; compile the C++ first, and run creature_setup.py at least once before). Nothing is
overwritten (delete an asset to have it rebuilt). No level is touched: she finds her way alone.
Summary in the Output Log (LogPython, prefix [apex]).

 1. M_Apex_Light           /Game/10-Arts/Materials/Creatures: unlit, white hot, scalar "Glow". It
                           hides the placeholder model: she is a silhouette of light.
 2. DA_Creature_Veilleuse  /Game/20-Blueprints/Ennemy/Creatures: her archetype. Blind and deaf, slow,
                           behaviours Drain Touch, Seek Light, Wander.
 3. BP_Creature_Veilleuse  copy of BP_MainEnemy with the Creature and Apex Glow components.
 4. DA_Apex_Veilleuse      /Game/30-Game_Settings/Data/ApexCreature: rarity, travels, encounters.
                           Config/DefaultGame.ini already points at it.

Work lamps (decoys) are the native actor Apex Lure Lamp: place them by hand.
Written without the editor at hand: a renamed property is reported and skipped, the rest goes on.
Test: apex.near, then apex.show; apex.debug 1, creature.Debug 1. Doc: Docs/Veilleuse/README.md.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

MATERIAL_DIR = "/Game/10-Arts/Materials/Creatures"
MATERIAL_NAME = "M_Apex_Light"
CREATURE_DIR = "/Game/20-Blueprints/Ennemy/Creatures"
SOURCE_PAWN = "/Game/20-Blueprints/Ennemy/MainEnemy/BP_MainEnemy"
ARCHETYPE_NAME = "DA_Creature_Veilleuse"
PAWN_NAME = "BP_Creature_Veilleuse"
DATA_DIR = "/Game/30-Game_Settings/Data/ApexCreature"
DATA_NAME = "DA_Apex_Veilleuse"

report = []


def log(msg):
    unreal.log("[apex] " + msg)
    report.append(msg)


def exists(path):
    return unreal.EditorAssetLibrary.does_asset_exist(path)


def save(path):
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def set_props(obj, props):
    for key, value in props.items():
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            log("  ! %s.%s: %s" % (type(obj).__name__, key, exc))


def struct(obj, name, props):
    value = obj.get_editor_property(name)
    set_props(value, props)
    obj.set_editor_property(name, value)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return None


def behavior(outer, cls_name, props=None):
    cls = getattr(unreal, cls_name, None)
    if cls is None:
        log("  ! behaviour class %s missing (plugin off or not compiled?)" % cls_name)
        return None
    b = unreal.new_object(cls, outer=outer)
    set_props(b, props or {})
    return b


def ensure_material():
    path = MATERIAL_DIR + "/" + MATERIAL_NAME
    if exists(path):
        log("%s exists, kept as is" % MATERIAL_NAME)
        return unreal.load_asset(path)
    if DRY:
        log("would create " + path)
        return None
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        MATERIAL_NAME, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        log("! could not create " + path)
        return None
    set_props(material, {"shading_model": unreal.MaterialShadingModel.MSM_UNLIT, "used_with_skeletal_mesh": True})
    lib = unreal.MaterialEditingLibrary
    glow = lib.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -700, 0)
    set_props(glow, {"parameter_name": "Glow", "default_value": 1.0})
    color = lib.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -700, -250)
    set_props(color, {"parameter_name": "Color", "default_value": unreal.LinearColor(9.0, 11.0, 12.0, 1.0)})
    mult = lib.create_material_expression(material, unreal.MaterialExpressionMultiply, -350, -150)
    lib.connect_material_expressions(color, "", mult, "A")
    lib.connect_material_expressions(glow, "", mult, "B")
    lib.connect_material_property(mult, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(material)
    save(path)
    log("created " + path)
    return material


def ensure_archetype():
    path = CREATURE_DIR + "/" + ARCHETYPE_NAME
    if exists(path):
        log("%s exists, kept as is" % ARCHETYPE_NAME)
        return unreal.load_asset(path)
    if DRY:
        log("would create " + path)
        return None
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.CreatureArchetype)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ARCHETYPE_NAME, CREATURE_DIR, unreal.CreatureArchetype, factory)
    if asset is None:
        log("! could not create " + path)
        return None
    set_props(asset, {"display_name": game_text.text("La Veilleuse"), "territorial": False})
    tag = make_tag("Creature.Archetype.Veilleuse")
    if tag:
        asset.set_editor_property("archetype_tag", tag)
    # Blind and deaf: her behaviours look for light themselves.
    struct(asset, "senses", {"tracking": unreal.CreatureTracking.PERCEPTION, "use_sight": False, "use_hearing": False,
                             "notice_illuminance": 0.0, "max_notice_distance": 6000.0})
    # She never runs: walking is enough to get away from her, if you can see where you walk.
    struct(asset, "speeds", {"sneak": 90.0, "walk": 170.0, "run": 170.0, "sprint": 170.0})
    struct(asset, "attack", {"range": 170.0, "damage": 45.0, "windup_time": 0.7, "recovery_time": 2.0, "cooldown": 5.0})
    behaviors = [b for b in (
        behavior(asset, "CreatureBehavior_DrainTouch"),
        behavior(asset, "CreatureBehavior_SeekLight"),
        behavior(asset, "CreatureBehavior_Wander", {"speed": unreal.CreatureSpeed.SNEAK, "prefer_dark": False}),
    ) if b]
    asset.set_editor_property("behaviors", behaviors)
    save(path)
    log("created %s (%d behaviours)" % (path, len(behaviors)))
    return asset


def find_or_add_component(subsystem, bp, cls, name):
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    for handle in handles:
        obj = lib.get_associated_object(lib.get_data(handle))
        if obj and obj.get_class() == cls.static_class():
            return obj
    params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
    handle, fail = subsystem.add_new_subobject(params)
    if not lib.is_handle_valid(handle):
        log("! %s: could not add %s: %s" % (bp.get_name(), name, fail))
        return None
    subsystem.rename_subobject(handle, unreal.Text(name))
    return lib.get_associated_object(lib.get_data(handle))


def ensure_pawn(archetype, material):
    path = CREATURE_DIR + "/" + PAWN_NAME
    if exists(path):
        log("%s exists, kept as is" % PAWN_NAME)
        return unreal.load_asset(path)
    if DRY:
        log("would create " + path)
        return None
    if not exists(SOURCE_PAWN):
        log("! %s not found: make %s by hand (any character + Creature + Apex Glow)" % (SOURCE_PAWN, PAWN_NAME))
        return None
    bp = unreal.EditorAssetLibrary.duplicate_asset(SOURCE_PAWN, path)
    if bp is None:
        log("! could not duplicate " + SOURCE_PAWN)
        return None
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    creature = find_or_add_component(subsystem, bp, unreal.CreatureComponent, "Creature")
    if creature and archetype:
        set_props(creature, {"archetype": archetype})
    glow = find_or_add_component(subsystem, bp, unreal.ApexGlowComponent, "ApexGlow")
    if glow and material:
        set_props(glow, {"body_material": material})
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    cdo = unreal.get_default_object(bp.generated_class())
    set_props(cdo, {"ai_controller_class": unreal.CreatureAIController.static_class(),
                    "auto_possess_ai": unreal.AutoPossessAI.PLACED_IN_WORLD_OR_SPAWNED})
    try:
        cdo.set_editor_property("behavior_tree", None)  # the brain drives her
    except Exception:
        pass
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(path)
    log("created " + path)
    return bp


def ensure_definition(pawn):
    path = DATA_DIR + "/" + DATA_NAME
    if exists(path):
        log("%s exists, kept as is" % DATA_NAME)
        return
    if DRY:
        log("would create " + path)
        return
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.ApexCreatureDefinition)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(DATA_NAME, DATA_DIR, unreal.ApexCreatureDefinition, factory)
    if asset is None:
        log("! could not create " + path)
        return
    # Rarity, travel and encounter values: the C++ defaults are hers.
    set_props(asset, {"display_name": game_text.text("La Veilleuse")})
    if pawn:
        set_props(asset, {"pawn_class": pawn.generated_class()})
    else:
        log("  ! %s has no Pawn Class yet: set it by hand" % DATA_NAME)
    save(path)
    log("created " + path)


def main():
    for name in ("CreatureArchetype", "ApexCreatureDefinition", "ApexGlowComponent"):
        if getattr(unreal, name, None) is None:
            log("! class %s not found: compile the project with ApexCreature and CreatureAI first" % name)
            return
    material = ensure_material()
    archetype = ensure_archetype()
    ensure_definition(ensure_pawn(archetype, material))
    log("Done: %d line(s)%s." % (len(report), " (dry run)" if DRY else ""))


main()
