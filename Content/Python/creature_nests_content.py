"""Unreal console: py creature_nests_content.py [--dry] [--overwrite]

Creates the DATA of the CreatureNests plugin (compile the C++ first). No level is touched: nest
sites are placed BY HAND (Place Actors > Creature Nest Site) where a nest makes sense.

  /Game/30-Game_Settings/Data/CreatureNests/DA_Nest_Spores    spore cluster: fast, fragile, hates light
  /Game/30-Game_Settings/Data/CreatureNests/DA_Nest_Couvee    brood: slow, tough, lets creatures out

The purge mission of the Dispatch (DA_DM_Purge_Nids) is made by dispatch_content.py.
Config/DefaultGame.ini already points the settings at these paths. Existing assets are kept unless
--overwrite. Summary in the Output Log (LogPython, prefix [nests]). Written without the editor at
hand: a property that was renamed is reported and skipped, the rest goes on.
Placeholder look: engine sphere; make a Blueprint child of CreatureNestActor for the real one and
put it in the definition's Nest Actor Class.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/CreatureNests"
CREATURE_DIR = "/Game/20-Blueprints/Ennemy/Creatures"
PLACEHOLDER_MESH = "/Engine/BasicShapes/Sphere.Sphere"

report = []


def log(msg):
    unreal.log("[nests] " + msg)
    report.append(msg)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return unreal.GameplayTag()


TEXT_KEYS = {"display_name", "description"}


def set_props(obj, props):
    for key, value in props.items():
        if key in TEXT_KEYS and isinstance(value, str):
            value = game_text.text(value)
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            log("  ! %s.%s: %s" % (type(obj).__name__, key, exc))


def resistance(kind, multiplier):
    r = unreal.CreatureNestResistance()
    set_props(r, {"damage_kind": make_tag(kind), "multiplier": multiplier})
    return r


def soft_class(path):
    if not unreal.EditorAssetLibrary.does_asset_exist(path.split(".")[0]):
        log("  ! %s not found (run creature_setup.py first?): creatures left empty" % path)
        return None
    bp = unreal.EditorAssetLibrary.load_asset(path.split(".")[0])
    return bp.generated_class() if bp else None


def make_definition(name, props):
    path = DATA_DIR + "/" + name
    exists = unreal.EditorAssetLibrary.does_asset_exist(path)
    if exists and not OVERWRITE:
        log("%s already exists, kept (use --overwrite)" % name)
        return unreal.EditorAssetLibrary.load_asset(path)
    if DRY:
        log("would create " + path)
        return None
    if exists:
        asset = unreal.EditorAssetLibrary.load_asset(path)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        asset = tools.create_asset(name, DATA_DIR, unreal.CreatureNestDefinition, unreal.DataAssetFactory())
    if asset is None:
        log("! could not create " + path)
        return None
    set_props(asset, props)
    mesh = unreal.EditorAssetLibrary.load_asset(PLACEHOLDER_MESH)
    if mesh:
        set_props(asset, {"mesh": mesh})
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    log("+ " + name)
    return asset


def main():
    spores = make_definition("DA_Nest_Spores", {
        "kind": make_tag("Nest.Kind.Spore"),
        "display_name": "Grappe de spores",
        "description": "Une moisissure grise qui gonfle en grappes humides. Elle déteste la lumière et brûle comme du papier.",
        "growth_hours": 10.0,
        "growing_from": 0.25,
        "max_health_seed": 20.0,
        "max_health_mature": 120.0,
        "heal_per_hour": 0.15,
        "resistances": [resistance("Nest.Damage.Fire", 3.0), resistance("Nest.Damage.Explosion", 2.0),
                        resistance("Nest.Damage.Light", 1.5), resistance("Nest.Damage.Impact", 0.4)],
        "light_harm_lux": 0.4,
        "light_damage_per_second": 4.0,
        "lit_growth_multiplier": 0.1,
        "spread_interval_hours": unreal.Vector2D(18.0, 34.0),
        "spread_chance": 0.5,
        "same_zone_chance": 0.4,
        "pressure_seed": 0.15,
        "pressure_growing": 0.35,
        "pressure_mature": 0.7,
        "scale_seed": 0.25,
        "scale_mature": 0.9,
        "discover_distance": 900.0,
    })
    brood_props = {
        "kind": make_tag("Nest.Kind.Brood"),
        "display_name": "Couvée",
        "description": "Une masse de chair tiède collée au plafond, qui respire. Quelque chose en sort quand on a le dos tourné.",
        "growth_hours": 24.0,
        "growing_from": 0.2,
        "max_health_seed": 60.0,
        "max_health_mature": 400.0,
        "heal_per_hour": 0.08,
        "resistances": [resistance("Nest.Damage.Fire", 2.5), resistance("Nest.Damage.Explosion", 2.5),
                        resistance("Nest.Damage.Light", 0.5), resistance("Nest.Damage.Impact", 0.15)],
        "light_harm_lux": 1.5,
        "light_damage_per_second": 2.0,
        "lit_growth_multiplier": 0.4,
        "spread_interval_hours": unreal.Vector2D(30.0, 50.0),
        "spread_chance": 0.4,
        "same_zone_chance": 0.5,
        "pressure_seed": 0.25,
        "pressure_growing": 0.6,
        "pressure_mature": 1.2,
        "scale_seed": 0.35,
        "scale_mature": 1.4,
        "discover_distance": 1500.0,
        "max_alive": 2,
        "spawn_interval_seconds": 75.0,
        "spawn_player_distance": 3000.0,
        "defenders_when_hurt": 1,
        "defender_cooldown_seconds": 30.0,
    }
    creature = soft_class(CREATURE_DIR + "/BP_Creature_Listener")
    if creature:
        brood_props["spawn_class"] = creature
    make_definition("DA_Nest_Couvee", brood_props)
    log("Done: %d line(s)%s." % (len(report), " (dry run)" if DRY else ""))


main()
