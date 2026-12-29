"""Unreal console: py weapons_content.py [--dry] [--overwrite]

Creates the weapons of the ship: rare, worn, short of rounds. No level is touched.
  /Game/30-Game_Settings/Data/Weapons/Arsenal   weapon data (the numbers of each weapon)
  /Game/30-Game_Settings/Data/Weapons/Quirks    quirks: what makes a found weapon different from the next
  /Game/30-Game_Settings/Data/Item/Ammo         rounds (stackable items, shared by hand and Dispatch)
  /Game/30-Game_Settings/Data/Item/Weapons      the weapons as items: lockers, bodies, armory
Player Blueprint: Weapons Manager (two weapons at most), Weapon Trigger, Inventory Ammo Source, Weapon Item
Receiver, Weapon Save. Inputs: attack (left click), reload (R), next (wheel), holster (H), drop (J).

Run it BEFORE upgrades_content.py (one magazine upgrade per weapon) and sounds_setup.py (weapon sounds).
Rounds come from the zone stocks (Resource.Ammo, see dispatch_content.py): what the player loots, the crew
will not find, and the reverse. The whole ship holds about 160 pistol rounds, or 64 shells: never both.

Existing assets are left alone unless --overwrite. Melee weapons are placeholders made of simple shapes, and
every placement in the hand has to be adjusted by eye (Attach Offset). Summary in the Output Log, [weapons].
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

WEAPON_DIR = "/Game/30-Game_Settings/Data/Weapons/Arsenal"
QUIRK_DIR = "/Game/30-Game_Settings/Data/Weapons/Quirks"
AMMO_DIR = "/Game/30-Game_Settings/Data/Item/Ammo"
ITEM_DIR = "/Game/30-Game_Settings/Data/Item/Weapons"

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
INPUT_ACTIONS = "/Game/30-Game_Settings/Input/Actions"
IMC_DEFAULT = "/Game/30-Game_Settings/Input/IMC_Default"
INPUT_MAPPING = "/Game/20-Blueprints/Context/Data/InputMapping/DA_InputMapping_Character"

ARMS_ANIM = "/Game/20-Blueprints/Weapon/Animations/ABP_FP_Weapon"
SHOOT_MONTAGE = "/Game/20-Blueprints/Weapon/Animations/FP_Rifle_Shoot_Montage"
MESHES = "/Game/10-Arts/Meshes/Weapons"
ARMS_COMPONENT = "First Person Mesh"
HAND_SOCKET = "HandGrip_R"
CYLINDER = "/Engine/BasicShapes/Cylinder"
CUBE = "/Engine/BasicShapes/Cube"

report = []
failures = []

# --------------------------------------------------------------------------------------------
# Rounds
# --------------------------------------------------------------------------------------------
# key, tag, name, description, stack, sell price, zone units per round, stock,
#   loot weight, min, max, containers, required zone traits
AMMO_TABLE = [
    ("Pistol", "Ammo.Pistol", "Balles de 9 mm", "Le calibre de la sécurité. On les compte, on ne les gaspille pas.",
     30, 2, 0.2, "Resource.Ammo", 1.6, 2, 6, ["Container.Safe", "Container.Locker", "Container.Desk"], []),
    ("Shells", "Ammo.Shells", "Cartouches de chasse", "Chevrotine. Chacune vaut une vie, la vôtre ou la sienne.",
     12, 5, 0.5, "Resource.Ammo", 0.7, 1, 3, ["Container.Safe", "Container.Locker"], []),
    ("Nails", "Ammo.Nails", "Clous de coque", "Pour fixer des plaques d'acier. Traversent aussi le reste.",
     60, 1, 0.1, "Resource.Parts", 0.9, 5, 12, ["Container.Toolbox", "Container.Crate"], ["Zone.Trait.Industrial"]),
    ("Flares", "Ammo.Flares", "Fusées de détresse", "Elles brûlent vingt secondes, même dans le vide.",
     5, 6, 0.5, "Resource.Ammo", 0.5, 1, 1, ["Container.Safe", "Container.Locker", "Container.Crate"], []),
    ("Charges", "Ammo.Charges", "Charges de dégagement", "Pour faire sauter une cloison bloquée. Reculez.",
     3, 12, 2.0, "Resource.Ammo", 0.2, 1, 1, ["Container.Crate"], ["Zone.Trait.Industrial"]),
    ("Plasma", "Ammo.Plasma", "Cartouche de plasma", "Trois découpes nettes par cartouche.",
     9, 5, 0.34, "Resource.Power", 0.35, 1, 3, ["Container.Toolbox", "Container.Crate"], ["Zone.Trait.Industrial"]),
]

# --------------------------------------------------------------------------------------------
# Quirks
# --------------------------------------------------------------------------------------------
# key, name (after the weapon's), weight, melee, ranged, multipliers
QUIRK_TABLE = [
    ("BentSight", "mire tordue", 1.2, False, True, {"Spread": 1.7}),
    ("SawnOff", "canon scié", 0.6, False, True, {"Spread": 2.0, "Damage": 1.25, "Noise": 1.3}),
    ("Muffled", "étouffée au feutre", 0.6, False, True, {"Noise": 0.45, "Damage": 0.9, "Wear": 1.3}),
    ("LooseSpring", "ressort fatigué", 1.2, False, True, {"JamChance": 1.8, "ReloadTime": 1.2}),
    ("LongMagazine", "chargeur allongé", 0.5, False, True, {"Magazine": 1.4, "ReloadTime": 1.15}),
    ("Customised", "soignée par son propriétaire", 0.3, True, True, {"Damage": 1.15, "Wear": 0.7, "JamChance": 0.6}),
    ("Taped", "rafistolée au ruban", 1.4, True, True, {"Wear": 1.5}),
    ("Weighted", "lestée", 0.8, True, False, {"Damage": 1.3, "Rate": 0.8}),
    ("Sharpened", "affûtée", 0.7, True, False, {"Damage": 1.25, "Wear": 1.35}),
    ("Rusted", "rongée par la rouille", 1.0, True, True, {"Damage": 0.85, "Wear": 1.6}),
]

# --------------------------------------------------------------------------------------------
# Weapons
# --------------------------------------------------------------------------------------------
# data = UWeaponData, loot = (stock, zone units, weight, containers, traits), gear = what it is worth to a
# crew member (skill bonus, combat power, wear per mission, per fight, break chance per fight).
# A creature has about 100 health: read the damage as "blows to bring one down", before its armour.
COMMON_MELEE = {"WeaponType": "MELEE", "BaseAmmo": 0, "MaxAmmo": 0, "JamThreshold": 0.0, "WornDamageShare": 0.55,
                "NoiseLoudness": 0.35, "NoiseRange": 900.0}
COMMON_RANGED = {"WeaponType": "RANGED", "BaseAmmo": 0, "SpareAmmo": 0, "bFullAuto": False}

WEAPON_TABLE = [
    {"key": "KitchenKnife", "name": "Couteau de cuisine", "desc": "Rapide, discret, et bien trop court.",
     "kinds": ["Blade"], "shape": (CUBE, (0.012, 0.035, 0.32)), "price": 2,
     "data": dict(COMMON_MELEE, BaseDamage=24.0, AttackRange=130.0, AttackRate=2.0, StrikeDelay=0.08,
                  MaxDurability=45.0, WearPerAttack=1.5, BrokenDamageShare=0.25, NoiseLoudness=0.15, NoiseRange=400.0),
     "loot": ("Resource.Tools", 0.5, 0.8, ["Container.Desk", "Container.Locker", "Container.Crate"], ["Zone.Trait.Crew"]),
     "gear": ({"Combat": 1}, 0.10, 0.02, 0.10, 0.05)},
    {"key": "Crowbar", "name": "Pied-de-biche", "desc": "Ouvre les casiers et ce qui se met en travers.",
     "kinds": ["Blunt"], "shape": (CYLINDER, (0.035, 0.035, 0.7)), "price": 4,
     "data": dict(COMMON_MELEE, BaseDamage=34.0, AttackRange=180.0, AttackRate=1.15, StrikeDelay=0.18,
                  MaxDurability=120.0, WearPerAttack=1.5, BrokenDamageShare=0.4, RecoilPitch=0.4),
     "loot": ("Resource.Tools", 1.0, 0.6, ["Container.Toolbox", "Container.Crate", "Container.Locker"], []),
     "gear": ({"Engineering": 1, "Combat": 1}, 0.15, 0.02, 0.05, 0.01)},
    {"key": "HullWrench", "name": "Clé de coque", "desc": "Quatre kilos d'acier. Lente, mais elle brise ce que la lumière a figé.",
     "kinds": ["Blunt"], "shape": (CYLINDER, (0.055, 0.055, 0.85)), "price": 4,
     "data": dict(COMMON_MELEE, BaseDamage=52.0, AttackRange=190.0, AttackRate=0.75, StrikeDelay=0.32,
                  MaxDurability=150.0, WearPerAttack=1.5, BrokenDamageShare=0.4, RecoilPitch=0.8, NoiseLoudness=0.5, NoiseRange=1400.0),
     "loot": ("Resource.Tools", 1.0, 0.45, ["Container.Toolbox", "Container.Crate"], ["Zone.Trait.Industrial"]),
     "gear": ({"Engineering": 2, "Combat": 1}, 0.18, 0.02, 0.05, 0.01)},
    {"key": "SecurityBaton", "name": "Matraque de sécurité", "desc": "Faite pour les passagers ivres. Presque increvable.",
     "kinds": ["Blunt"], "shape": (CYLINDER, (0.03, 0.03, 0.55)), "price": 5,
     "data": dict(COMMON_MELEE, BaseDamage=26.0, AttackRange=160.0, AttackRate=1.7, StrikeDelay=0.1,
                  MaxDurability=190.0, WearPerAttack=1.0, BrokenDamageShare=0.3),
     "loot": ("Resource.Weapons", 0.5, 1.2, ["Container.Locker", "Container.Safe"], []),
     "gear": ({"Security": 1, "Combat": 1}, 0.18, 0.01, 0.05, 0.01)},
    {"key": "FireAxe", "name": "Hache d'incendie", "desc": "Derrière une vitre, à chaque pont. Un coup suffit souvent. Le manche ne tient pas longtemps.",
     "kinds": ["Blade"], "shape": (CUBE, (0.03, 0.16, 0.8)), "price": 6,
     "data": dict(COMMON_MELEE, BaseDamage=78.0, AttackRange=200.0, AttackRate=0.65, StrikeDelay=0.38,
                  MaxDurability=60.0, WearPerAttack=2.0, BrokenDamageShare=0.3, RecoilPitch=1.0, NoiseLoudness=0.5, NoiseRange=1400.0),
     "loot": ("Resource.Tools", 1.5, 0.3, ["Container.Locker", "Container.Crate"], []),
     "gear": ({"Combat": 2}, 0.28, 0.02, 0.12, 0.05)},
    {"key": "ServicePistol", "name": "Pistolet de service", "desc": "L'arme des agents. Précis, bruyant, toujours presque vide.",
     "kinds": ["Pierce"], "mesh": "Pistol", "ammo": "Pistol", "price": 25,
     "data": dict(COMMON_RANGED, BaseDamage=30.0, AttackRange=6000.0, AttackRate=4.0, MaxAmmo=10, ReloadTime=1.8,
                  SpreadAngle=0.8, RecoilPitch=1.1, MaxDurability=120.0, WearPerAttack=1.0, MaxJamChance=0.18,
                  NoiseLoudness=1.0, NoiseRange=4000.0),
     "loot": ("Resource.Weapons", 1.0, 1.0, ["Container.Safe", "Container.Locker"], []),
     "gear": ({"Combat": 2}, 0.35, 0.03, 0.10, 0.03)},
    {"key": "CaptainRevolver", "name": "Revolver du commandant", "desc": "Une pièce de vitrine qui tire encore. Chaque balle se charge à la main.",
     "kinds": ["Pierce"], "mesh": "Pistol", "ammo": "Pistol", "price": 60,
     "data": dict(COMMON_RANGED, BaseDamage=62.0, AttackRange=6000.0, AttackRate=1.6, MaxAmmo=6, ReloadTime=0.65,
                  bLoadsOneByOne=True, SpreadAngle=0.5, RecoilPitch=2.6, Penetration=1, MaxDurability=90.0, WearPerAttack=1.2,
                  JamThreshold=0.2, MaxJamChance=0.08, NoiseLoudness=1.2, NoiseRange=5000.0),
     "loot": ("Resource.Valuables", 4.0, 0.15, ["Container.Safe", "Container.Luggage"], ["Zone.Trait.Luxury"]),
     "gear": ({"Combat": 3}, 0.42, 0.02, 0.10, 0.02)},
    {"key": "SecuritySMG", "name": "Pistolet-mitrailleur de sécurité", "desc": "Trois balles à chaque pression. Il vide une poche en une peur.",
     "kinds": ["Pierce"], "mesh": "Rifle", "ammo": "Pistol", "price": 45,
     "data": dict(COMMON_RANGED, BaseDamage=19.0, AttackRange=4500.0, AttackRate=2.2, TriggerMode="BURST", BurstCount=3,
                  BurstInterval=0.07, MaxAmmo=24, ReloadTime=2.4, SpreadAngle=1.8, RecoilPitch=0.6, MaxDurability=150.0,
                  WearPerAttack=0.7, MaxJamChance=0.22, NoiseLoudness=1.0, NoiseRange=4500.0),
     "loot": ("Resource.Weapons", 1.5, 0.35, ["Container.Safe", "Container.Locker"], ["Zone.Trait.Sealed"]),
     "gear": ({"Combat": 3}, 0.50, 0.04, 0.16, 0.06)},
    {"key": "PumpShotgun", "name": "Fusil à pompe", "desc": "De près, il règle tout. De loin, il prévient tout le pont.",
     "kinds": ["Pierce"], "mesh": "Rifle", "ammo": "Shells", "price": 50,
     "data": dict(COMMON_RANGED, BaseDamage=13.0, ProjectilesPerShot=8, AttackRange=2200.0, AttackRate=0.95, MaxAmmo=4,
                  ReloadTime=0.75, bLoadsOneByOne=True, SpreadAngle=4.5, RecoilPitch=3.2, MaxDurability=80.0,
                  WearPerAttack=1.8, MaxJamChance=0.2, NoiseLoudness=1.4, NoiseRange=6500.0),
     "loot": ("Resource.Weapons", 1.5, 0.45, ["Container.Safe", "Container.Locker"], []),
     "gear": ({"Combat": 3}, 0.55, 0.04, 0.15, 0.05)},
    {"key": "NailGun", "name": "Cloueur de coque", "desc": "Un outil. Silencieux, faible, et ses clous se trouvent dans tous les ateliers.",
     "kinds": ["Pierce"], "mesh": "Pistol", "ammo": "Nails", "price": 12,
     "data": dict(COMMON_RANGED, BaseDamage=12.0, bFullAuto=True, AttackRange=1500.0, AttackRate=6.0, MaxAmmo=20, ReloadTime=2.6,
                  SpreadAngle=2.4, RecoilPitch=0.25, MaxDurability=140.0, WearPerAttack=0.8, JamThreshold=0.5, MaxJamChance=0.3,
                  NoiseLoudness=0.4, NoiseRange=1100.0),
     "loot": ("Resource.Tools", 1.5, 0.35, ["Container.Toolbox", "Container.Crate"], ["Zone.Trait.Industrial"]),
     "gear": ({"Engineering": 1, "Combat": 1}, 0.25, 0.04, 0.12, 0.06)},
    {"key": "FlareGun", "name": "Pistolet de détresse", "desc": "Un seul coup, mais le feu fait fuir presque tout, et les nids brûlent.",
     "kinds": ["Fire"], "mesh": "Pistol", "ammo": "Flares", "price": 15,
     "data": dict(COMMON_RANGED, BaseDamage=65.0, AttackRange=3500.0, AttackRate=1.0, MaxAmmo=1, ReloadTime=2.2, SpreadAngle=1.5,
                  RecoilPitch=1.8, ExplosionRadius=180.0, MaxDurability=30.0, WearPerAttack=1.5, MaxJamChance=0.1,
                  NoiseLoudness=0.8, NoiseRange=3000.0),
     "loot": ("Resource.Tools", 1.0, 0.25, ["Container.Safe", "Container.Locker", "Container.Crate"], []),
     "gear": ({"Combat": 1}, 0.25, 0.04, 0.20, 0.05)},
    {"key": "PlasmaCutter", "name": "Découpeur à plasma", "desc": "Maintenir pour chauffer, relâcher pour trancher. Traverse tout ce qui est aligné.",
     "kinds": ["Fire", "Blade"], "mesh": "Rifle", "ammo": "Plasma", "price": 40,
     "data": dict(COMMON_RANGED, BaseDamage=105.0, AttackRange=900.0, AttackRate=0.8, TriggerMode="CHARGE", ChargeTime=1.1, MaxAmmo=3,
                  ReloadTime=3.0, SpreadAngle=0.2, Penetration=4, RecoilPitch=1.2, MaxDurability=45.0, WearPerAttack=2.0,
                  JamThreshold=0.4, MaxJamChance=0.25, NoiseLoudness=0.7, NoiseRange=2200.0),
     "loot": ("Resource.Tools", 3.0, 0.12, ["Container.Crate"], ["Zone.Trait.Industrial"]),
     "gear": ({"Engineering": 2, "Combat": 2}, 0.40, 0.05, 0.20, 0.08)},
    {"key": "ChargeLauncher", "name": "Lanceur de charges", "desc": "Prévu pour dégager les cloisons. Personne n'a jamais testé dans un couloir.",
     "kinds": ["Explosive"], "mesh": "GrenadeLauncher", "ammo": "Charges", "price": 80,
     "data": dict(COMMON_RANGED, BaseDamage=170.0, AttackRange=4000.0, AttackRate=0.6, MaxAmmo=1, ReloadTime=3.2, SpreadAngle=1.0,
                  RecoilPitch=4.0, ExplosionRadius=420.0, MaxDurability=24.0, WearPerAttack=2.0, MaxJamChance=0.1,
                  NoiseLoudness=1.6, NoiseRange=9000.0),
     "loot": ("Resource.Weapons", 2.0, 0.1, ["Container.Crate", "Container.Safe"], ["Zone.Trait.Sealed"]),
     "gear": ({"Combat": 4}, 0.65, 0.05, 0.25, 0.08)},
]

# (component class, name on the Blueprint, properties)
PLAYER_COMPONENTS = [
    ("WeaponsManagerComponent", "WeaponsManager", {"MaxCarriedWeapons": 2}),
    ("WeaponTriggerComponent", "WeaponTrigger", {}),
    ("InventoryAmmoSourceComponent", "InventoryAmmoSource", {}),
    ("WeaponItemReceiverComponent", "WeaponItemReceiver", {}),
    ("WeaponSaveComponent", "WeaponSave", {}),
]

# (action, tag, key, events)
INPUTS = [
    ("IA_WeaponAttack", "Action.Weapon.Attack", "LeftMouseButton", ["STARTED", "COMPLETED"]),
    ("IA_WeaponReload", "Action.Weapon.Reload", "R", ["STARTED"]),
    ("IA_WeaponNext", "Action.Weapon.Next", "MouseScrollDown", ["STARTED"]),
    ("IA_WeaponHolster", "Action.Weapon.Holster", "H", ["STARTED"]),
    ("IA_WeaponDrop", "Action.Weapon.Drop", "J", ["STARTED"]),
]


# --------------------------------------------------------------------------------------------
# Helpers (same as upgrades_content.py)
# --------------------------------------------------------------------------------------------
def log(msg):
    unreal.log("[weapons] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[weapons] ! " + msg)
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
    fail("gameplay tag %s could not be built (is it in Config/Tags/Weapons.ini? restart the editor after adding it)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    try:
        if c.import_text("(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)):
            return c
    except Exception:
        pass
    fail("tag container %s could not be built" % (names,))
    return unreal.GameplayTagContainer()


def has_class(name):
    return hasattr(unreal, name)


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


def existing(path):
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def zone_loot(asset, stock, units, weight, containers, traits, low=1, high=1):
    if not has_class("ZoneLootFragment"):
        return None
    f = unreal.new_object(unreal.ZoneLootFragment, outer=asset)
    setp(f, "Resource", tag(stock))
    setp(f, "UnitsPerItem", float(units))
    setp(f, "Weight", float(weight))
    setp(f, "MinQuantity", low)
    setp(f, "MaxQuantity", high)
    setp(f, "ContainerTags", tags(*containers))
    setp(f, "RequiredZoneTraits", tags(*traits))
    return f


# --------------------------------------------------------------------------------------------
# Steps
# --------------------------------------------------------------------------------------------
def build_ammo():
    log("Rounds")
    for (key, ammo_tag, name, desc, stack, price, units, stock, weight, low, high, containers, traits) in AMMO_TABLE:
        asset = make_asset(AMMO_DIR, "DA_Ammo_" + key, unreal.ItemDefinition)
        if not asset:
            continue
        setp(asset, "DisplayName", game_text.text(name))
        setp(asset, "Description", game_text.text(desc))
        setp(asset, "StackingType", unreal.ItemStackingType.STACKABLE)
        setp(asset, "MaxStackSize", stack)
        setp(asset, "SellPrice", price)
        setp(asset, "Categories", tags("Item.Ammo"))
        ammo = unreal.new_object(unreal.AmmoItemFragment, outer=asset)
        setp(ammo, "AmmoType", tag(ammo_tag))
        fragments = [ammo, zone_loot(asset, stock, units, weight, containers, traits, low, high)]
        if has_class("DispatchSupplyFragment"):
            supply = unreal.new_object(unreal.DispatchSupplyFragment, outer=asset)
            setp(supply, "Resource", tag(stock))
            setp(supply, "UnitsPerItem", float(units))
            fragments.append(supply)
        setp(asset, "Fragments", [f for f in fragments if f])
        save("%s/DA_Ammo_%s" % (AMMO_DIR, key))
        log("  + %s" % name)


def build_quirks():
    log("Quirks")
    for (key, name, weight, melee, ranged, mods) in QUIRK_TABLE:
        asset = make_asset(QUIRK_DIR, "DA_Quirk_" + key, unreal.WeaponQuirk)
        if not asset:
            continue
        setp(asset, "DisplayName", game_text.text(name))
        setp(asset, "Weight", float(weight))
        setp(asset, "bForMelee", melee)
        setp(asset, "bForRanged", ranged)
        stats = unreal.WeaponStatMods()
        for stat, value in mods.items():
            setp(stats, stat, float(value))
        setp(asset, "Mods", stats)
        save("%s/DA_Quirk_%s" % (QUIRK_DIR, key))
        log("  + %s" % name)


def build_weapon_data(row):
    name = "DA_Weapon_" + row["key"]
    asset = make_asset(WEAPON_DIR, name, unreal.WeaponData)
    if not asset:
        return
    setp(asset, "WeaponName", game_text.text(row["name"]))
    setp(asset, "DamageKinds", tags(*["Damage.Kind." + k for k in row["kinds"]]))
    enums = {"WeaponType": "WeaponType", "TriggerMode": "WeaponTriggerMode"}
    for prop, value in row["data"].items():
        setp(asset, prop, getattr(getattr(unreal, enums[prop]), value) if prop in enums else value)
    if row.get("ammo"):
        setp(asset, "AmmoType", tag("Ammo." + row["ammo"]))
    # First person: the hand of the arms when they have the socket, else in front of the camera.
    setp(asset, "bOverrideMovement", False)
    setp(asset, "AttachComponentName", unreal.Name(ARMS_COMPONENT))
    setp(asset, "AttachSocketName", unreal.Name(HAND_SOCKET))
    anim = unreal.EditorAssetLibrary.load_blueprint_class(ARMS_ANIM) if unreal.EditorAssetLibrary.does_asset_exist(ARMS_ANIM) else None
    if anim:
        setp(asset, "AnimInstance", anim)
    if row.get("mesh"):
        setp(asset, "WeaponMesh", existing("%s/%s/SKM_%s" % (MESHES, row["mesh"], row["mesh"])))
        setp(asset, "StaticMesh", existing("%s/%s/SM_%s" % (MESHES, row["mesh"], row["mesh"])))
        montage = existing(SHOOT_MONTAGE)
        if montage:
            setp(asset, "AttackMontage", montage)
    else:
        (shape, scale) = row["shape"]
        setp(asset, "StaticMesh", unreal.load_asset(shape))
        setp(asset, "StaticMeshScale", unreal.Vector(*scale))
    save("%s/%s" % (WEAPON_DIR, name))
    log("  + %s" % row["name"])


def build_weapon_item(row):
    name = "DA_Item_" + row["key"]
    data = existing("%s/DA_Weapon_%s" % (WEAPON_DIR, row["key"]))
    if not data and not DRY:
        fail("%s: weapon data missing, item skipped" % row["key"])
        return
    asset = make_asset(ITEM_DIR, name, unreal.ItemDefinition)
    if not asset:
        return
    setp(asset, "DisplayName", game_text.text(row["name"]))
    setp(asset, "Description", game_text.text(row["desc"]))
    setp(asset, "StackingType", unreal.ItemStackingType.UNIQUE)
    setp(asset, "SellPrice", row["price"])
    setp(asset, "Categories", tags("Item.Weapon"))

    weapon = unreal.new_object(unreal.WeaponItemFragment, outer=asset)
    setp(weapon, "WeaponData", data)
    melee = not row.get("ammo")
    setp(weapon, "ConditionRange", unreal.Vector2D(0.35, 0.85) if melee else unreal.Vector2D(0.25, 0.7))
    setp(weapon, "MagazineRange", unreal.Vector2D(0.0, 0.5))
    setp(weapon, "QuirkChance", 0.35)
    setp(weapon, "Quirks", [q for q in (existing("%s/DA_Quirk_%s" % (QUIRK_DIR, r[0])) for r in QUIRK_TABLE) if q])
    if not melee:
        setp(weapon, "AmmoItem", existing("%s/DA_Ammo_%s" % (AMMO_DIR, row["ammo"])))
    fragments = [weapon, zone_loot(asset, *row["loot"])]

    if has_class("DispatchGearFragment"):
        (bonus, combat, wear, wear_fight, brk) = row["gear"]
        gear = unreal.new_object(unreal.DispatchGearFragment, outer=asset)
        stats = unreal.DispatchGearStats()
        setp(stats, "GearTag", tag("Dispatch.Gear.Weapon"))
        setp(stats, "SkillBonus10", {getattr(unreal.DispatchMissionSkill, k.upper()): v for k, v in bonus.items()})
        setp(stats, "CombatPower01", combat)
        setp(stats, "WearPerMission01", wear)
        setp(stats, "WearPerEncounter01", wear_fight)
        setp(stats, "BreakChancePerEncounter01", brk)
        setp(gear, "Stats", stats)
        fragments.append(gear)
    setp(asset, "Fragments", [f for f in fragments if f])
    save("%s/%s" % (ITEM_DIR, name))


def build_weapons():
    log("Weapons")
    for row in WEAPON_TABLE:
        build_weapon_data(row)
        build_weapon_item(row)


def find_component_template(handles, cls):
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj and obj.get_class().is_child_of(cls):
            return obj
    return None


def ensure_player():
    log("Player")
    bp = unreal.load_asset(PLAYER_BP)
    if bp is None:
        fail("%s not found" % PLAYER_BP)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    added = False
    for (cls_name, label, props) in PLAYER_COMPONENTS:
        cls = getattr(unreal, cls_name, None)
        if cls is None:
            fail("%s missing (plugin disabled or not compiled?)" % cls_name)
            continue
        if find_component_template(handles, cls.static_class()):
            log("  %s already on the player, kept as is" % label)
            continue
        if DRY:
            log("  would add %s" % label)
            continue
        params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
        handle, why = subsystem.add_new_subobject(params)
        if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
            fail("could not add %s: %s" % (label, why))
            continue
        subsystem.rename_subobject(handle, unreal.Text(label))
        comp = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(
            unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle))
        for prop, value in props.items():
            setp(comp, prop, value)
        added = True
        log("  + %s" % label)
    if added:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        save(PLAYER_BP)


def ensure_inputs():
    log("Inputs")
    imc = unreal.load_asset(IMC_DEFAULT)
    da = unreal.load_asset(INPUT_MAPPING)
    if imc is None or da is None:
        fail("missing %s or %s: map the inputs by hand" % (IMC_DEFAULT, INPUT_MAPPING))
        return
    taken = {}
    for mapping in imc.get_editor_property("mappings"):
        action = mapping.get_editor_property("action")
        key = str(mapping.get_editor_property("key").get_editor_property("key_name"))
        taken.setdefault(key, action.get_name() if action else "?")
    for (name, tag_name, key_name, events) in INPUTS:
        path = "%s/%s" % (INPUT_ACTIONS, name)
        if DRY:
            log("  would set up %s (%s) -> %s" % (name, key_name, tag_name))
            continue
        action = existing(path)
        if action is None:
            action = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, INPUT_ACTIONS, unreal.InputAction, unreal.InputAction_Factory())
            if action is None:
                fail("could not create " + path)
                continue
            setp(action, "value_type", unreal.InputActionValueType.BOOLEAN)
            save(path)
        if name in taken.values():
            log("  %s already has a key" % name)
        elif key_name in taken:
            fail("key %s already does %s: choose another one for %s in IMC_Default" % (key_name, taken[key_name], name))
        else:
            key = unreal.Key()
            key.set_editor_property("key_name", key_name)
            imc.map_key(action, key)
            log("  + %s on %s" % (name, key_name))
        action_tag = tag(tag_name)
        da.set_tag_mapping(action, action_tag, [getattr(unreal.TriggerEvent, e) for e in events])
    save(IMC_DEFAULT)
    save(INPUT_MAPPING)


def main():
    for cls in ("WeaponData", "WeaponQuirk", "WeaponItemFragment", "AmmoItemFragment"):
        if not has_class(cls):
            unreal.log_error("[weapons] class %s not found: are WeaponSystem and InventoryWeapons enabled and compiled?" % cls)
            return
    for step in (build_ammo, build_quirks, build_weapons, ensure_player, ensure_inputs):
        try:
            step()
        except Exception as exc:  # the other steps still run
            fail("step %s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)." % (len(report), len(failures)))
    for f in failures:
        unreal.log_warning("[weapons] ! " + f)


main()
