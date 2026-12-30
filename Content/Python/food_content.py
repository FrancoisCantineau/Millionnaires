"""Unreal console: py food_content.py [--dry]

Creates what is eaten on the ship, besides the ration (no level is touched), Docs/Vivres:
  DA_Item_Vegetables      fresh, given by the hydroponic beds and found in the fridges
  DA_Item_LuxuryCan       the best meal on board, rare
  DA_Item_EnergyBar       small, everywhere
  DA_Item_SpoiledRation   fills a little then makes sick; feeds the farms instead
Each has its consumable config, DA_Food_*. dispatch_supplies_content.py then makes them loot and supplies.

Existing assets are left alone. Output Log, LogPython, prefix [food].
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
ITEM_DIR = "/Game/30-Game_Settings/Data/Item"

# item, name, description, stack, effect class, its values
FOODS = [
    ("DA_Item_Vegetables", "Légumes de la serre", "Pleins de terre et de lumière artificielle. Ne se gardent pas.", 6,
     "HungerEffect", {"HungerAmount": 18.0}),
    ("DA_Item_LuxuryCan", "Conserve du Zénith", "Canard confit, étiquette dorée. Quelqu'un a payé cette boîte une fortune.", 3,
     "HungerEffect", {"HungerAmount": 60.0}),
    ("DA_Item_EnergyBar", "Barre énergétique", "Goût caramel, d'après l'emballage.", 6, "HungerEffect", {"HungerAmount": 12.0}),
    ("DA_Item_SpoiledRation", "Ration avariée", "Gonflée, tiède. Ça se mange si on n'a pas le choix. Les serres, elles, ne font pas les difficiles.", 6,
     "SpoiledFoodEffect", {}),
]

report = []
failures = []


def log(msg):
    unreal.log("[food] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[food] ! " + msg)
    failures.append(msg)


def pythonize(name):
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    return re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name).lower()


def setp(obj, name, value):
    for candidate in (name, pythonize(name)):
        try:
            obj.set_editor_property(candidate, value)
            return True
        except Exception:
            continue
    fail("cannot set %s.%s" % (type(obj).__name__, name))
    return False


def make_asset(name, cls):
    path = "%s/%s" % (ITEM_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("  = %s exists, kept as is" % name)
        return unreal.load_asset(path), False
    if DRY:
        log("  + would create %s" % path)
        return None, False
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ITEM_DIR, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset, asset is not None


def save(asset):
    unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)


def build(name, title, desc, stack, effect_cls, values):
    cls = getattr(unreal, effect_cls, None)
    if cls is None:
        fail("%s missing (NeedsConsumables off?): %s not created" % (effect_cls, name))
        return
    config, new = make_asset(name.replace("DA_Item_", "DA_Food_"), unreal.ConsumableConfig)
    if new:
        effect = unreal.new_object(cls, outer=config)
        for key, value in values.items():
            setp(effect, key, value)
        setp(effect, "EffectDescription", game_text.text(title))
        setp(config, "Effects", [effect])
        save(config)
    item, new = make_asset(name, unreal.ItemDefinition)
    if not new:
        return
    setp(item, "DisplayName", game_text.text(title))
    setp(item, "Description", game_text.text(desc))
    setp(item, "StackingType", unreal.ItemStackingType.STACKABLE)
    setp(item, "MaxStackSize", stack)
    fragment = unreal.new_object(unreal.ConsumableItemFragment, outer=item)
    setp(fragment, "Config", config)
    setp(item, "Fragments", [fragment])
    save(item)
    log("  + %s (%s)" % (name, title))


def main():
    for row in FOODS:
        try:
            build(*row)
        except Exception as exc:  # keep going: every item is independent
            fail("%s failed: %s" % (row[0], exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[food] ! " + f)


main()
