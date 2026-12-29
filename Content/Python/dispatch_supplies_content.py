"""Unreal console: py dispatch_supplies_content.py [--dry]

What the player finds on foot becomes useful to the crew (no level is touched):
  1. Existing items (ration, medkit, battery, workbench materials) get a Dispatch Supply fragment: handed
     over on the control room terminal, they go to the stores.
  2. The food, the medkit and the battery get a Zone Loot fragment: found in the containers of the zones
     that still hold food, medicine or power, and taken from the same stock as the crew's expeditions.
  3. Three items to arm the crew: DA_Item_CrewSidearm, DA_Item_CrewBaton, DA_Item_CrewVest. They are found
     in the security lockers and only work in the crew's hands.

Fragments already there are never changed, and nothing is removed: running it twice is safe.
Run it after apply_retouches.py and food_content.py (the items) and upgrades_content.py (the materials).
Output Log, LogPython, prefix [supplies].
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = False

ITEM_DIR = "/Game/30-Game_Settings/Data/Item"

report = []
failures = []


def log(msg):
    unreal.log("[supplies] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[supplies] ! " + msg)
    failures.append(msg)


def pythonize(name):
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    name = re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name)
    return name.lower()


def setp(obj, name, value):
    for candidate in (name, pythonize(name)):
        try:
            obj.set_editor_property(candidate, value)
            return True
        except Exception:
            continue
    fail("cannot set %s.%s" % (type(obj).__name__, name))
    return False


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is it in Config/Tags?)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    text_value = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if c.import_text(text_value):
            return c
    except Exception:
        pass
    fail("tag container %s could not be built" % (names,))
    return unreal.GameplayTagContainer()


def text(s):
    return game_text.text(s)


def make_asset(directory, name, cls):
    path = "%s/%s" % (directory, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("  = %s exists" % path)
            return None
        asset = unreal.load_asset(path)
        if asset:
            return asset
    if DRY:
        log("  + would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", cls)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def save(asset):
    if asset and not DRY:
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)


def getp(obj, name):
    for candidate in (name, pythonize(name)):
        try:
            return obj.get_editor_property(candidate)
        except Exception:
            continue
    fail("cannot read %s.%s" % (type(obj).__name__, name))
    return None


def has_fragment(item, cls):
    return any(isinstance(f, cls) for f in (getp(item, "Fragments") or []) if f)


def supply(item, resource, units=1.0):
    f = unreal.new_object(unreal.DispatchSupplyFragment, outer=item)
    setp(f, "Resource", tag(resource))
    setp(f, "UnitsPerItem", float(units))
    return f


def zone_loot(item, resource, weight, most, containers, traits=()):
    f = unreal.new_object(unreal.ZoneLootFragment, outer=item)
    setp(f, "Resource", tag(resource))
    setp(f, "UnitsPerItem", 1.0)
    setp(f, "Weight", float(weight))
    setp(f, "MinQuantity", 1)
    setp(f, "MaxQuantity", most)
    setp(f, "ContainerTags", tags(*containers))
    setp(f, "RequiredZoneTraits", tags(*traits))
    return f


def add_fragments(item, new):
    setp(item, "Fragments", list(getp(item, "Fragments") or []) + new)


# asset path (under ITEM_DIR or absolute), resource, zone loot (weight, most, containers) or None
SUPPLIES = [
    (ITEM_DIR + "/DA_Item_Ration", "Resource.Food.Preserved",
     (3.0, 2, ["Container.Fridge", "Container.Locker", "Container.Luggage"])),
    (ITEM_DIR + "/DA_Item_Medkit", "Resource.Medical", (2.0, 1, ["Container.Medical", "Container.Locker"])),
    # Made by food_content.py. Vegetables are also what a hydroponic bed gives.
    (ITEM_DIR + "/DA_Item_Vegetables", "Resource.Food.Fresh", (3.0, 2, ["Container.Fridge"])),
    (ITEM_DIR + "/DA_Item_SpoiledRation", "Resource.Compost",
     (1.0, 2, ["Container.Fridge", "Container.Locker"])),
    (ITEM_DIR + "/DA_Item_LuxuryCan", "Resource.Food.Preserved", (0.5, 1, ["Container.Luggage", "Container.Safe"])),
    (ITEM_DIR + "/DA_Item_EnergyBar", "Resource.Food.Preserved", (0.8, 1, ["Container.Desk", "Container.Luggage"])),
    (ITEM_DIR + "/DA_Item_Battery", "Resource.Power", (1.5, 1, ["Container.Toolbox", "Container.Desk", "Container.Locker"])),
]


def material_supplies():
    """The workbench materials worth one unit of a stock: the ones that already name it."""
    found = []
    if not hasattr(unreal, "UpgradeMaterialFragment"):
        return found
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    for data in registry.get_assets_by_path("/Game/30-Game_Settings/Data", recursive=True):
        if not str(data.asset_name).startswith("DA_Mat_"):
            continue
        item = data.get_asset()
        for f in getp(item, "Fragments") or []:
            if isinstance(f, unreal.UpgradeMaterialFragment):
                found.append((item, getp(f, "StockResource")))
    return found


def build_supplies():
    log("Supplies")
    loot_on = hasattr(unreal, "ZoneLootFragment")
    if not loot_on:
        log("  (ZoneLootBridge off: no Zone Loot fragment)")
    for path, resource, loot in SUPPLIES:
        item = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
        if not isinstance(item, unreal.ItemDefinition):
            fail("%s missing or not an item: run py apply_retouches.py first" % path)
            continue
        new = []
        if not has_fragment(item, unreal.DispatchSupplyFragment):
            new.append(supply(item, resource))
        if loot_on and not has_fragment(item, unreal.ZoneLootFragment):
            new.append(zone_loot(item, resource, loot[0], loot[1], loot[2]))
        if not new:
            log("  = %s already done" % path)
            continue
        if DRY:
            log("  + would add %d fragment(s) to %s" % (len(new), path))
            continue
        add_fragments(item, new)
        save(item)
        log("  + %s -> %s" % (path, resource))
    for item, resource in material_supplies():
        if DRY or has_fragment(item, unreal.DispatchSupplyFragment):
            continue
        f = unreal.new_object(unreal.DispatchSupplyFragment, outer=item)
        setp(f, "Resource", resource)
        setp(f, "UnitsPerItem", 1.0)
        add_fragments(item, [f])
        save(item)
        log("  + %s (workbench material)" % item.get_name())


# asset, name, description, gear tag, skills, protection, combat, wear per mission, per fight, break chance,
# zone loot (resource, weight, containers)
CREW_GEAR = [
    ("DA_Item_CrewSidearm", "Arme de bord codée",
     "Arme de service verrouillée sur les empreintes de l'équipage. Inutile dans vos mains, précieuse dans les leurs.",
     "Dispatch.Gear.Weapon", {"COMBAT": 2}, 0.0, 0.35, 0.03, 0.10, 0.03,
     ("Resource.Weapons", 1.0, ["Container.Locker", "Container.Safe"])),
    ("DA_Item_CrewBaton", "Matraque électrique codée",
     "Même serrure d'empreintes que les armes de bord. Une décharge, puis on court.",
     "Dispatch.Gear.Weapon", {"COMBAT": 1, "SECURITY": 1}, 0.0, 0.20, 0.03, 0.08, 0.02,
     ("Resource.Weapons", 1.5, ["Container.Locker"])),
    ("DA_Item_CrewVest", "Gilet pare-lames de la sécurité",
     "Taillé pour quelqu'un d'autre. Quelqu'un de l'équipage en aura l'usage.",
     "Dispatch.Gear.Armor", {}, 0.30, 0.0, 0.10, 0.10, 0.0,
     ("Resource.Weapons", 1.0, ["Container.Locker"])),
]


def build_crew_gear():
    log("Gear for the crew")
    for (name, title, desc, gear_tag, skills, protection, combat, wear, fight_wear, breaks, loot) in CREW_GEAR:
        item = make_asset(ITEM_DIR, name, unreal.ItemDefinition)
        if not item:
            continue
        setp(item, "DisplayName", text(title))
        setp(item, "Description", text(desc))
        setp(item, "StackingType", unreal.ItemStackingType.UNIQUE)
        gear = unreal.new_object(unreal.DispatchGearFragment, outer=item)
        stats = unreal.DispatchGearStats()
        setp(stats, "DisplayName", text(title))
        setp(stats, "GearTag", tag(gear_tag))
        setp(stats, "SkillBonus10", {getattr(unreal.DispatchMissionSkill, k): v for k, v in skills.items()})
        setp(stats, "Protection01", protection)
        setp(stats, "CombatPower01", combat)
        setp(stats, "WearPerMission01", wear)
        setp(stats, "WearPerEncounter01", fight_wear)
        setp(stats, "BreakChancePerEncounter01", breaks)
        setp(gear, "Stats", stats)
        fragments = [gear]
        if hasattr(unreal, "ZoneLootFragment"):
            fragments.append(zone_loot(item, loot[0], loot[1], 1, loot[2]))
        setp(item, "Fragments", fragments)
        save(item)
        log("  + %s (%s)" % (name, title))


def main():
    if not hasattr(unreal, "DispatchSupplyFragment"):
        fail("DispatchInventoryBridge is off: nothing to do")
    else:
        for step in (build_supplies, build_crew_gear):
            try:
                step()
            except Exception as exc:  # keep going: every step is independent
                fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[supplies] ! " + f)


main()
