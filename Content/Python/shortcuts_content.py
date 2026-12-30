"""Unreal console: py shortcuts_content.py [--dry] [--overwrite]

Creates the DATA of the ship's shortcuts (no level is touched):
  /Game/30-Game_Settings/Data/Shortcuts/DA_ShortcutNetwork_Ship     ordinary ways, shortcuts, hints, lines
  /Game/30-Game_Settings/Data/Repairs/DA_Repair_Shortcut_*          repairs that open one (elevators)

Run upgrades_content.py first (the parts). Config/DefaultGame.ini already points at these assets.
What to place in the levels, by hand: Docs/Raccourcis/README.md.

The tables are plain literals: Tools/CodeChecks/check_shortcuts.py reads them (tags, plan links, travel costs of
the Dispatch, and that every shortcut is worth opening). Change them freely, run the check, then this script
with --overwrite.
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

NETWORK_DIR = "/Game/30-Game_Settings/Data/Shortcuts"
NETWORK_ASSET = "DA_ShortcutNetwork_Ship"
REPAIR_DIR = "/Game/30-Game_Settings/Data/Repairs"
MATERIAL_DIR = "/Game/30-Game_Settings/Data/Upgrades/Materials"

HOME = "Zone.Command.ControlRoom"

# Ordinary ways, both directions: zone, zone, minutes. The way from HOME to a zone is the travel cost of
# dispatch_content.py: change both together.
WALKS = [
    ("Zone.Command.ControlRoom", "Zone.Neutral", 1.0),
    ("Zone.Neutral", "Zone.Quarter", 1.0),
    ("Zone.Quarter", "Zone.Food.Storeroom", 1.0),
    ("Zone.Quarter", "Zone.Medbay", 2.0),
    ("Zone.Quarter", "Zone.Quarter.Tech", 1.5),
    ("Zone.Quarter", "Zone.Quarter.Stairs", 0.5),
    ("Zone.Quarter", "Zone.Quarter.Deck2", 1.0),
    ("Zone.Quarter.Deck2", "Zone.Quarter.Deck3", 1.0),
    ("Zone.Neutral", "Zone.Passenger", 4.0),
    ("Zone.Passenger", "Zone.Passenger.Atrium", 1.0),
    ("Zone.Passenger.Atrium", "Zone.Passenger.Shops", 1.0),
    ("Zone.Passenger.Atrium", "Zone.Passenger.Suites", 3.0),
    ("Zone.Passenger", "Zone.Command", 8.0),
    ("Zone.Neutral", "Zone.Food.Kitchen", 3.0),
    ("Zone.Food.Kitchen", "Zone.Food.ColdStorage", 1.0),
    ("Zone.Food.Kitchen", "Zone.Food.Hydroponics", 4.0),
    ("Zone.Neutral", "Zone.Technical.Workshop", 5.0),
    ("Zone.Technical.Workshop", "Zone.Technical.Ducts", 1.0),
    ("Zone.Technical.Workshop", "Zone.Technical.Substation", 4.0),
    ("Zone.Technical.Substation", "Zone.Cargo", 2.0),
    ("Zone.Cargo", "Zone.Engine", 4.0),
    ("Zone.Neutral", "Zone.Security", 5.0),
]

# tag, kind, name, opens from, other side, minutes, crew uses it, links of the ship plan, hint once spotted,
# line on the radio when it opens (speaker, text) or None. In the order the terminal lists them.
SHORTCUTS = [
    ("Shortcut.Base.ServiceDoor", "DOOR", "Porte de service de la base", "Zone.Technical.Ducts", "Zone.Command.ControlRoom", 3.0, True,
     ["l134"], "Barrée côté gaines techniques.",
     ("Mara", "C'est toi, derrière le mur ? Cette porte n'avait pas bougé depuis le départ. On rentre par là, maintenant.")),
    ("Shortcut.Service.SubstationDuct", "DUCT", "Conduit de la sous-station", "Zone.Technical.Substation", "Zone.Technical.Ducts", 3.0, True,
     ["l135"], "Encombré : à dégager, d'un côté ou de l'autre.",
     ("Meridian", "Conduit de la sous-station : passage rétabli. Largeur non réglementaire.")),
    ("Shortcut.Service.KitchenDuct", "DUCT", "Conduit des cuisines", "Zone.Food.Kitchen", "Zone.Technical.Ducts", 2.0, True,
     ["l136"], "Encombré : à dégager, d'un côté ou de l'autre.", None),
    ("Shortcut.Service.StageDuct", "DUCT", "Trappe sous la scène", "Zone.Technical.Ducts", "Zone.Passenger.Atrium", 2.0, True,
     ["l137"], "Encombrée de décors : à dégager.",
     ("Mara", "Tu es sorti sous la scène du théâtre ? J'aurais payé pour voir ça.")),
    ("Shortcut.Service.CargoDuct", "DUCT", "Conduit de la soute", "Zone.Cargo", "Zone.Technical.Ducts", 3.0, True,
     ["l138"], "Encombré : à dégager, d'un côté ou de l'autre.", None),
    ("Shortcut.Technical.NozzleGallery", "DOOR", "Galerie des tuyères", "Zone.Engine", "Zone.Technical.Substation", 3.0, True,
     ["l133"], "Verrouillée côté machines.",
     ("Meridian", "Galerie des tuyères ouverte. La température y est compatible avec un passage bref.")),
    ("Shortcut.Engine.FreightElevator", "ELEVATOR", "Monte-charge des machines", "Zone.Engine", "Zone.Neutral", 2.0, True,
     ["l124"], "Hors service : son relais est à refaire, en bas, côté machines.",
     ("Mara", "Le monte-charge remonte ! Des machines à la rotonde sans traverser tout le vaisseau. Tu te rends compte ?")),
    # Too hot for a team: the player only.
    ("Shortcut.Cargo.CoolantDuct", "DUCT", "Conduit de refroidissement", "Zone.Cargo", "Zone.Engine", 2.0, False,
     ["l131"], "Encombré de givre et de débris : à dégager.", None),
    ("Shortcut.Suites.DropLadder", "LADDER", "Échelle de secours des suites", "Zone.Passenger.Suites", "Zone.Passenger.Atrium", 1.0, True,
     [], "Repliée : elle se décroche d'en haut, côté suites.", None),
    ("Shortcut.Quarters.GardenHatch", "HATCH", "Trappe du jardin", "Zone.Quarter.Tech", "Zone.Quarter", 0.5, True,
     ["l11"], "S'ouvre par en dessous, depuis le pont technique.", None),
    ("Shortcut.Quarters.KitchenHatch", "HATCH", "Trappe de la cuisine", "Zone.Quarter.Tech", "Zone.Quarter", 1.0, True,
     ["l25"], "S'ouvre depuis le conduit, en dessous.", None),
    ("Shortcut.Quarters.InfirmaryBackDoor", "DOOR", "Porte arrière de l'infirmerie", "Zone.Medbay", "Zone.Quarter", 1.0, True,
     ["l33"], "Barrée côté infirmerie.", None),
    ("Shortcut.Quarters.LaundryDoor", "DOOR", "Porte de service de la laverie", "Zone.Quarter.Deck2", "Zone.Quarter.Stairs", 0.5, True,
     ["l51"], "Barrée côté laverie.", None),
    ("Shortcut.Quarters.GreenhouseLadder", "LADDER", "Échelle de la serre", "Zone.Quarter.Deck3", "Zone.Quarter.Deck2", 0.5, True,
     ["l61"], "Repliée : elle se décroche depuis la serre.", None),
]

# Repairs that open a shortcut: asset, shortcut (= Repair Tag of the point), prompt, seconds, noise,
# [(DA_Mat_<key>, name, stock it comes from, count)]. No makeshift: it holds, or it does not run.
REPAIRS = [
    ("DA_Repair_Shortcut_FreightElevator", "Shortcut.Engine.FreightElevator", "Refaire le relais du monte-charge", 18.0, 0.9,
     [("PowerCell", "cellule d'énergie", "Resource.Power", 1), ("Wire", "câble de cuivre", "Resource.Parts", 2)]),
]

report = []
failures = []


def log(msg):
    unreal.log("[shortcuts] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[shortcuts] ! " + msg)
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
    if not name:
        return t
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is it in Config/Tags/Shortcuts.ini?)" % name)
    return unreal.GameplayTag()


def make_asset(directory, name, cls):
    """The asset to fill, or None if it is there already (without --overwrite) or cannot be made."""
    path = "%s/%s" % (directory, name)
    exists = unreal.EditorAssetLibrary.does_asset_exist(path)
    if exists and not OVERWRITE:
        log("= %s exists (use --overwrite to rebuild)" % path)
        return None
    if DRY:
        log("+ would create %s" % path)
        return None
    if exists:
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", cls)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def build_network():
    asset = make_asset(NETWORK_DIR, NETWORK_ASSET, unreal.ShortcutNetworkDefinition)
    if not asset:
        return
    setp(asset, "HomeZone", tag(HOME))

    walks = []
    for (a, b, minutes) in WALKS:
        walk = unreal.ShortcutWalk()
        setp(walk, "ZoneA", tag(a))
        setp(walk, "ZoneB", tag(b))
        setp(walk, "Minutes", minutes)
        walks.append(walk)
    setp(asset, "Walks", walks)

    shortcuts = []
    for (name, kind, title, a, b, minutes, crew, links, hint, line) in SHORTCUTS:
        d = unreal.ShortcutDef()
        setp(d, "Tag", tag(name))
        setp(d, "Name", game_text.text(title))
        setp(d, "Kind", getattr(unreal.ShortcutKind, kind))
        setp(d, "FromZone", tag(a))
        setp(d, "ToZone", tag(b))
        setp(d, "Minutes", minutes)
        setp(d, "bCrewUsesIt", crew)
        setp(d, "MapLinks", [unreal.Name(x) for x in links])
        setp(d, "Hint", game_text.text(hint))
        if line:
            setp(d, "Speaker", unreal.Name(line[0]))
            setp(d, "OpenedLine", game_text.text(line[1]))
        shortcuts.append(d)
    setp(asset, "Shortcuts", shortcuts)

    unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
    log("+ %s (%d ways, %d shortcuts)" % (NETWORK_ASSET, len(walks), len(shortcuts)))


def build_repairs():
    for (name, shortcut, prompt, seconds, noise, needed) in REPAIRS:
        asset = make_asset(REPAIR_DIR, name, unreal.RepairRecipe)
        if not asset:
            continue
        setp(asset, "RepairTag", tag(shortcut))
        setp(asset, "Prompt", game_text.text(prompt))
        setp(asset, "RepairSeconds", seconds)
        setp(asset, "NoiseLoudness", noise)
        parts = []
        for (key, label, resource, count) in needed:
            item = unreal.load_asset("%s/DA_Mat_%s" % (MATERIAL_DIR, key))
            if not item:
                fail("DA_Mat_%s missing (run upgrades_content.py first): %s asks for none" % (key, name))
                continue
            part = unreal.RepairPart()
            setp(part, "Item", item)
            setp(part, "Count", count)
            setp(part, "Name", game_text.text(label))
            setp(part, "Resource", tag(resource))
            parts.append(part)
        setp(asset, "Parts", parts)
        setp(asset, "bMakeshiftAllowed", False)
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
        log("+ %s" % name)


def main():
    for step in (build_network, build_repairs):
        try:
            step()
        except Exception as exc:  # keep going: every step is independent
            fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d problem(s)%s." % (len(failures), " (dry run)" if DRY else ""))


main()
