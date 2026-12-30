"""Unreal console: py upgrades_content.py [--dry] [--overwrite]

Creates the starting DATA of the workbench progression (Upgrades plugin), no level is touched:
  /Game/30-Game_Settings/Data/Upgrades/Materials   materials (items): scrap, springs, electronics...
  /Game/30-Game_Settings/Data/Upgrades/Plans       plans to find (teach a schematic at the workbench)
  /Game/30-Game_Settings/Data/Upgrades/Upgrades    upgrade trees: flashlight, all weapons, one magazine per ranged weapon
  /Game/30-Game_Settings/Data/Upgrades/Recipes     recipes: repairs, a battery

Materials get a Zone Loot fragment (found in containers of the right zones, taken from the zone stocks,
so the Dispatch and the FPS share them) and, for one material per stock, an Upgrade Material fragment
(the workbench can also use the parts the crew brought back to the control room).

The game finds upgrade and recipe assets by itself (Project Settings > Game > Upgrades, auto-discovery).
Existing assets are left alone unless --overwrite. Every asset is independent: a failure is reported in
the summary (Output Log, LogPython, prefix [upgrades]) and the rest still runs.
Tune the numbers in the tables below and run it again with --overwrite.
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

ROOT = "/Game/30-Game_Settings/Data/Upgrades"
MAT_DIR = ROOT + "/Materials"
PLAN_DIR = ROOT + "/Plans"
UPGRADE_DIR = ROOT + "/Upgrades"
RECIPE_DIR = ROOT + "/Recipes"
WEAPON_DIR = "/Game/30-Game_Settings/Data/Weapons"
ITEM_DIR = "/Game/30-Game_Settings/Data/Item"

report = []
failures = []


def log(msg):
    unreal.log("[upgrades] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[upgrades] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# Helpers (same as dispatch_content.py)
# --------------------------------------------------------------------------------------------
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


def getp(obj, name, default=None):
    for candidate in (name, pythonize(name)):
        try:
            return obj.get_editor_property(candidate)
        except Exception:
            continue
    return default


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is it in Config/Tags/Upgrades.ini? restart the editor after adding it)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if c.import_text(text):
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
            log("  = %s exists (use --overwrite to rebuild)" % path)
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


def has_class(name):
    return hasattr(unreal, name)


# Created / found assets by short key, to build prices.
MATERIALS = {}
PLANS = {}


def amount(key, count):
    entry = unreal.UpgradeItemAmount()
    item = MATERIALS.get(key) or unreal.load_asset(MAT_DIR + "/DA_Mat_" + key)
    if not item:
        fail("material %s missing (run without --dry first)" % key)
    setp(entry, "Item", item)
    setp(entry, "Count", count)
    return entry


def price(materials, credits=0):
    p = unreal.UpgradePrice()
    setp(p, "Materials", [amount(k, n) for (k, n) in materials])
    setp(p, "Currency", credits)
    return p


def modifier(stat, multiply=1.0, add=0.0):
    m = unreal.UpgradeStatModifier()
    setp(m, "Stat", tag(stat))
    setp(m, "Multiply", float(multiply))
    setp(m, "Add", float(add))
    return m


def rank(description, materials, mods, hours=0.0, credits=0):
    r = unreal.UpgradeRank()
    setp(r, "Description", text(description))
    setp(r, "Price", price(materials, credits))
    setp(r, "WorkHours", float(hours))
    setp(r, "Modifiers", mods)
    return r


# --------------------------------------------------------------------------------------------
# 1. Materials
# --------------------------------------------------------------------------------------------
# key, name, description, rarity, stack, sell price,
#   zone loot (resource, weight, min, max, containers, required zone traits) or None,
#   stock resource for the workbench (one material per resource!) or None
MATERIAL_TABLE = [
    ("Scrap", "Ferraille", "Tôles, équerres, morceaux de coque. Il y en a partout, il en faut toujours.",
     "Common", 20, 1,
     ("Resource.Parts", 3.0, 1, 3, ["Container.Toolbox", "Container.Crate", "Container.Locker"], []),
     "Resource.Parts"),
    ("Springs", "Pièces mécaniques", "Ressorts, vis, goupilles. Les montres de luxe des passagers en sont pleines.",
     "Common", 20, 2,
     ("Resource.Parts", 2.0, 1, 2, ["Container.Toolbox", "Container.Crate", "Container.Desk"], []),
     None),
    ("Electronics", "Composants électroniques", "Cartes et puces récupérées sur des terminaux morts.",
     "Common", 15, 3,
     ("Resource.Parts", 1.2, 1, 2, ["Container.Desk", "Container.Toolbox", "Container.Locker"], ["Zone.Trait.Industrial"]),
     None),
    ("Wire", "Câble de cuivre", "Arraché aux gaines techniques. Ça se trouve là où il fait noir.",
     "Common", 20, 1,
     ("Resource.Parts", 1.5, 1, 3, ["Container.Toolbox", "Container.Crate"], []),
     None),
    ("Tape", "Ruban adhésif", "Répare tout, un temps.",
     "Common", 10, 1,
     ("Resource.Tools", 2.0, 1, 2, ["Container.Toolbox", "Container.Locker", "Container.Desk"], []),
     "Resource.Tools"),
    ("PowerCell", "Cellule d'énergie", "Une cellule encore chargée. Précieuse : la lampe en vit.",
     "Common", 10, 4,
     ("Resource.Power", 1.0, 1, 1, ["Container.Toolbox", "Container.Crate", "Container.Locker"], []),
     "Resource.Power"),
    ("Lens", "Lentille optique", "Prise sur un appareil photo de passager ou une longue-vue de salon.",
     "Rare", 5, 6,
     ("Resource.Valuables", 0.8, 1, 1, ["Container.Luggage", "Container.Safe", "Container.Desk"], ["Zone.Trait.Luxury"]),
     None),
    ("Superconductor", "Supraconducteur", "Une bobine de la sous-station. Rare, froide au toucher.",
     "Rare", 5, 15,
     ("Resource.Power", 0.25, 1, 1, ["Container.Crate", "Container.Toolbox"], ["Zone.Trait.Industrial", "Zone.Trait.Dark"]),
     None),
]


def build_materials():
    log("Materials")
    for (key, name, desc, rarity, stack, sell, loot, stock) in MATERIAL_TABLE:
        path = MAT_DIR + "/DA_Mat_" + key
        asset = make_asset(MAT_DIR, "DA_Mat_" + key, unreal.ItemDefinition)
        if not asset:
            MATERIALS[key] = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
            continue
        setp(asset, "DisplayName", text(name))
        setp(asset, "Description", text(desc))
        setp(asset, "StackingType", unreal.ItemStackingType.STACKABLE)
        setp(asset, "MaxStackSize", stack)
        setp(asset, "SellPrice", sell)
        setp(asset, "Categories", tags("Item.Material", "Item.Material." + rarity))
        fragments = []
        if stock:
            f = unreal.new_object(unreal.UpgradeMaterialFragment, outer=asset)
            setp(f, "StockResource", tag(stock))
            setp(f, "StockUnitsPerItem", 1.0)
            fragments.append(f)
        if loot and has_class("ZoneLootFragment"):
            (res, weight, mn, mx, containers, traits) = loot
            f = unreal.new_object(unreal.ZoneLootFragment, outer=asset)
            setp(f, "Resource", tag(res))
            setp(f, "UnitsPerItem", 1.0)
            setp(f, "Weight", float(weight))
            setp(f, "MinQuantity", mn)
            setp(f, "MaxQuantity", mx)
            setp(f, "ContainerTags", tags(*containers))
            setp(f, "RequiredZoneTraits", tags(*traits))
            fragments.append(f)
        elif loot:
            log("  (ZoneLootBridge off: %s gets no Zone Loot fragment, add it to loot tables by hand)" % key)
        setp(asset, "Fragments", fragments)
        save(asset)
        MATERIALS[key] = asset
        log("  + %s (%s)" % (key, name))


# --------------------------------------------------------------------------------------------
# 2. Plans
# --------------------------------------------------------------------------------------------
# key, name, description, schematics, zone loot (resource, weight, containers)
PLAN_TABLE = [
    ("FlashlightShielding", "Plan : lampe blindée",
     "Schéma d'un technicien : comment isoler une lampe des parasites. « Elles grésillent quand ça approche. »",
     ["Schematic.Flashlight.Shielding"], ("Resource.Information", 1.0, ["Container.Desk", "Container.Safe", "Container.Locker"])),
    ("WeaponOverhaul", "Manuel de l'armurier",
     "Le manuel d'entretien du poste de sécurité. Démontage complet, pièce par pièce.",
     ["Schematic.Weapons.Overhaul"], ("Resource.Information", 1.0, ["Container.Safe", "Container.Locker"])),
]


def build_plans():
    log("Plans")
    for (key, name, desc, schematics, loot) in PLAN_TABLE:
        asset = make_asset(PLAN_DIR, "DA_Plan_" + key, unreal.ItemDefinition)
        if not asset:
            continue
        setp(asset, "DisplayName", text(name))
        setp(asset, "Description", text(desc))
        setp(asset, "StackingType", unreal.ItemStackingType.UNIQUE)
        setp(asset, "Categories", tags("Item.Plan"))
        fragments = []
        f = unreal.new_object(unreal.UpgradeSchematicFragment, outer=asset)
        setp(f, "Schematics", tags(*schematics))
        setp(f, "bConsumeWhenLearned", True)
        fragments.append(f)
        if loot and has_class("ZoneLootFragment"):
            (res, weight, containers) = loot
            z = unreal.new_object(unreal.ZoneLootFragment, outer=asset)
            setp(z, "Resource", tag(res))
            setp(z, "Weight", float(weight))
            setp(z, "ContainerTags", tags(*containers))
            fragments.append(z)
        setp(asset, "Fragments", fragments)
        save(asset)
        PLANS[key] = asset
        log("  + %s" % key)


# --------------------------------------------------------------------------------------------
# 3. Upgrades
# --------------------------------------------------------------------------------------------
# Rarity rule: an early rank costs what one careful trip brings back; the last rank of a tree needs a
# rare material or a plan, and hours of the ship's clock (problems keep growing meanwhile).
B, D, BR, R, BM = "Stat.Flashlight.Battery", "Stat.Flashlight.Drain", "Stat.Flashlight.Brightness", "Stat.Flashlight.Range", "Stat.Flashlight.Beam"
SH, FT = "Stat.Flashlight.Shielding", "Stat.Flashlight.FlickerThreshold"
W, JC, JT, DU, SP = "Stat.Weapon.Wear", "Stat.Weapon.JamChance", "Stat.Weapon.JamClearTime", "Stat.Weapon.Durability", "Stat.Weapon.Spread"
MAG, RL = "Stat.Weapon.Magazine", "Stat.Weapon.ReloadTime"
# Suit (ZeroGravityUpgradesBridge): only matters where gravity fails, so cheap-ish but needs electronics.
ST, STP, STR, SPO, SG, SIT = ("Stat.Suit.ThrusterTank", "Stat.Suit.ThrusterPower", "Stat.Suit.ThrusterRefill",
                              "Stat.Suit.PushOff", "Stat.Suit.Grip", "Stat.Suit.ImpactTolerance")

# asset, id, name, description, group, order, required upgrades, schematic, ranks
UPGRADE_TABLE = [
    ("DA_Upg_FlashlightBattery", "Upgrade.Flashlight.Battery", "Batterie de la lampe",
     "Une batterie plus grosse, puis plus sobre. La lampe, c'est ce qui tient les choses à distance.",
     "Upgrade.Group.Flashlight", 0, [], None,
     [("Capacité +50 %", [("PowerCell", 2), ("Wire", 1)], [modifier(B, 1.5)], 0.0),
      ("Capacité +33 % (le double de l'origine)", [("PowerCell", 3), ("Electronics", 2)], [modifier(B, 1.3333)], 1.0),
      ("Régulateur : consommation -20 %, capacité +25 %", [("Superconductor", 1), ("Electronics", 2)], [modifier(D, 0.8), modifier(B, 1.25)], 2.0)]),
    ("DA_Upg_FlashlightReflector", "Upgrade.Flashlight.Reflector", "Réflecteur et lentille",
     "Plus loin, plus fort. Une lumière plus vive fige mieux ce qui craint la lumière.",
     "Upgrade.Group.Flashlight", 1, [], None,
     [("Portée +30 %, intensité +20 %", [("Lens", 1), ("Scrap", 2)], [modifier(R, 1.3), modifier(BR, 1.2)], 0.0),
      ("Faisceau concentré : portée +25 %, intensité +25 %, cône -15 %", [("Lens", 2), ("Electronics", 1)],
       [modifier(R, 1.25), modifier(BR, 1.25), modifier(BM, 0.85)], 1.0)]),
    ("DA_Upg_FlashlightShielding", "Upgrade.Flashlight.Shielding", "Blindage de la lampe",
     "La lampe grésille moins quand quelque chose approche. Elle grésille quand même.",
     "Upgrade.Group.Flashlight", 2, ["Upgrade.Flashlight.Battery"], "Schematic.Flashlight.Shielding",
     [("Parasites -35 %", [("Wire", 3), ("Scrap", 2)], [modifier(SH, 1.0, 0.35)], 0.5),
      ("Parasites -65 %, la lampe ne bégaie plus qu'à 7 % de batterie", [("Superconductor", 1), ("Electronics", 2)],
       [modifier(SH, 1.0, 0.3), modifier(FT, 0.5)], 2.0)]),
    ("DA_Upg_SuitThrusters", "Upgrade.Suit.Thrusters", "Propulseurs de combinaison",
     "Sans gravité, quelques secondes de poussée de plus font la différence entre une paroi et le vide.",
     "Upgrade.Group.Suit", 0, [], None,
     [("Réservoir +50 %", [("PowerCell", 1), ("Scrap", 2)], [modifier(ST, 1.5)], 0.5),
      ("Poussée +30 %, recharge +50 %", [("Electronics", 2), ("Wire", 2)], [modifier(STP, 1.3), modifier(STR, 1.5)], 1.0)]),
    ("DA_Upg_SuitGrip", "Upgrade.Suit.Grip", "Gants et renforts",
     "S'agripper plus vite, se pousser plus fort, encaisser les chocs quand la gravité revient.",
     "Upgrade.Group.Suit", 1, [], None,
     [("Prise +40 %, poussée sur paroi +20 %", [("Tape", 2), ("Scrap", 2)], [modifier(SG, 1.4), modifier(SPO, 1.2)], 0.5),
      ("Renforts : les chocs blessent 30 % plus tard", [("Scrap", 4), ("Springs", 2)], [modifier(SIT, 1.3)], 1.0)]),
    ("DA_Upg_WeaponsMaintenance", "Upgrade.Weapons.Maintenance", "Entretien des armes",
     "Graisse, ressorts neufs, culasses nettoyées. Pour toutes les armes.",
     "Upgrade.Group.Weapons", 0, [], None,
     [("Usure -20 %, enrayages -30 %", [("Tape", 2), ("Springs", 2)], [modifier(W, 0.8), modifier(JC, 0.7)], 0.0),
      ("Usure -20 %, désenrayage 40 % plus rapide", [("Springs", 3), ("Scrap", 2)], [modifier(W, 0.8), modifier(JT, 0.6)], 1.0)]),
    ("DA_Upg_WeaponsFrame", "Upgrade.Weapons.Frame", "Carcasses renforcées",
     "Les armes encaissent plus avant de casser, et restent précises en fin de vie.",
     "Upgrade.Group.Weapons", 1, ["Upgrade.Weapons.Maintenance"], None,
     [("Durabilité +25 %, dispersion des armes usées -15 %", [("Scrap", 4), ("Springs", 2)], [modifier(DU, 1.25), modifier(SP, 0.85)], 1.0),
      ("Durabilité +20 %", [("Scrap", 6), ("Electronics", 1)], [modifier(DU, 1.2)], 2.0)]),
]

# One magazine tree per ranged weapon data asset (Upgrade.Weapon.Magazine.<asset name>).
MAGAZINE_RANKS = [
    ("Chargeur +25 %", [("Springs", 2), ("Scrap", 2)], [modifier(MAG, 1.25)], 0.5),
    ("Chargeur +20 %, rechargement 15 % plus rapide", [("Springs", 3), ("Electronics", 1)], [modifier(MAG, 1.2), modifier(RL, 0.85)], 1.5),
]


def build_upgrade(asset_name, uid, name, desc, group, order, required, schematic, ranks, subjects=None):
    asset = make_asset(UPGRADE_DIR, asset_name, unreal.UpgradeDefinition)
    if not asset:
        return
    setp(asset, "UpgradeId", tag(uid))
    setp(asset, "DisplayName", text(name))
    setp(asset, "Description", text(desc))
    setp(asset, "Group", tag(group))
    setp(asset, "SortOrder", order)
    setp(asset, "RequiredUpgrades", tags(*required))
    if schematic:
        setp(asset, "Schematic", tag(schematic))
    setp(asset, "Subjects", subjects or [])
    setp(asset, "Ranks", [rank(d, m, mods, h) for (d, m, mods, h) in ranks])
    save(asset)
    log("  + %s" % uid)


def ranged_weapons():
    result = []
    assets = unreal.EditorAssetLibrary.list_assets(WEAPON_DIR, recursive=True, include_folder=False)
    for path in assets:
        data = unreal.load_asset(path)
        if not data or type(data).__name__ != "WeaponData":
            continue
        if getp(data, "WeaponType") != unreal.WeaponType.RANGED:
            continue
        if "/Arsenal/" in str(path) and getp(data, "MaxAmmo", 0) < 4:
            continue  # one or three shots: a longer magazine makes no sense
        result.append(data)
    return result


def build_upgrades():
    log("Upgrades")
    for row in UPGRADE_TABLE:
        build_upgrade(*row)
    for data in ranged_weapons():
        short = data.get_name().replace("DA_Weapon_", "")
        display = str(getp(data, "WeaponName", "")) or short
        build_upgrade("DA_Upg_Magazine_" + short, "Upgrade.Weapon.Magazine." + short, "Chargeur : " + display,
                      "Un chargeur rallongé pour cette arme. Plus de balles par chargeur, pas plus de balles au total.",
                      "Upgrade.Group.Weapons", 10, [], None, MAGAZINE_RANKS, subjects=[data])


# --------------------------------------------------------------------------------------------
# 4. Recipes
# --------------------------------------------------------------------------------------------
# asset, id, name, description, group, order, materials, outputs [(item path, count)], action, magnitude,
#   required upgrades, schematic
RECIPE_TABLE = [
    ("DA_Rec_RepairWeapon", "Recipe.Repair.Weapon", "Rafistoler une arme",
     "Remet en état l'arme en main, ou la plus usée (+35 de durabilité). À chaque rafistolage, elle remonte un peu moins haut.",
     "Upgrade.Group.Repair", 0, [("Tape", 1), ("Springs", 1)], [], "Upgrade.Action.RepairWeapon", 35.0, [], None),
    ("DA_Rec_OverhaulWeapon", "Recipe.Repair.WeaponOverhaul", "Révision complète",
     "Démonte et remonte l'arme la plus usée : comme neuve, vieux rafistolages compris.",
     "Upgrade.Group.Repair", 1, [("Scrap", 2), ("Springs", 2), ("Tape", 1)], [], "Upgrade.Action.OverhaulWeapon", 0.0,
     ["Upgrade.Weapons.Maintenance"], "Schematic.Weapons.Overhaul"),
    ("DA_Rec_StripWeapon", "Recipe.Salvage.Weapon", "Démonter une arme",
     "Sacrifie une arme portée pour ses pièces : une cassée d'abord. Les balles restées dedans sont perdues.",
     "Upgrade.Group.Repair", 2, [], [(MAT_DIR + "/DA_Mat_Springs", 2), (MAT_DIR + "/DA_Mat_Scrap", 1)],
     "Upgrade.Action.StripWeapon", 0.0, [], None),
    ("DA_Rec_Battery", "Recipe.Supplies.Battery", "Pile de lampe",
     "Une cellule d'énergie, du câble, et la lampe repart.",
     "Upgrade.Group.Supplies", 0, [("PowerCell", 1), ("Wire", 1)], [(ITEM_DIR + "/DA_Item_Battery", 1)], None, 0.0, [], None),
]


def build_recipes():
    log("Recipes")
    for (asset_name, rid, name, desc, group, order, mats, outputs, action, magnitude, required, schematic) in RECIPE_TABLE:
        out = []
        for (path, count) in outputs:
            item = unreal.load_asset(path)
            if not item:
                fail("%s: output %s missing, recipe skipped" % (rid, path))
                out = None
                break
            e = unreal.UpgradeItemAmount()
            setp(e, "Item", item)
            setp(e, "Count", count)
            out.append(e)
        if out is None:
            continue
        asset = make_asset(RECIPE_DIR, asset_name, unreal.CraftRecipe)
        if not asset:
            continue
        setp(asset, "RecipeId", tag(rid))
        setp(asset, "DisplayName", text(name))
        setp(asset, "Description", text(desc))
        setp(asset, "Group", tag(group))
        setp(asset, "SortOrder", order)
        setp(asset, "Price", price(mats))
        setp(asset, "Outputs", out)
        if action:
            setp(asset, "Action", tag(action))
            setp(asset, "ActionMagnitude", float(magnitude))
        setp(asset, "RequiredUpgrades", tags(*required))
        if schematic:
            setp(asset, "Schematic", tag(schematic))
        save(asset)
        log("  + %s" % rid)


# --------------------------------------------------------------------------------------------
def main():
    for cls in ("UpgradeDefinition", "CraftRecipe", "UpgradeMaterialFragment", "UpgradeSchematicFragment"):
        if not has_class(cls):
            unreal.log_error("[upgrades] class %s not found: is the Upgrades plugin enabled and compiled?" % cls)
            return
    build_materials()
    build_plans()
    build_upgrades()
    build_recipes()
    log("Done: %d line(s), %d problem(s)." % (len(report), len(failures)))
    for f in failures:
        unreal.log_warning("[upgrades] ! " + f)


main()
