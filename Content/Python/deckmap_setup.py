"""Unreal console: py deckmap_setup.py [--dry] [--overwrite]

Sets up the ship map (plugin DeckMap). No level is touched: only data assets, input and the
screen Blueprint's defaults.

  1. /Game/30-Game_Settings/Data/ShipMap/DA_ShipMap_Ship      whole ship, sections (plan deck "ship")
     /Game/30-Game_Settings/Data/ShipMap/DA_ShipMap_Quarters  crew quarters deck by deck (pg, p0..p3)
     Both imported from Docs/ShipMap/ship-plan.json (the plan editor's export). Zones of the rooms are
     set below (ROOM_ZONES, DECK_ZONES) so markers and power cuts land on the right rooms.
     Re-import later: open the asset > Import From Plan File (zones are kept).
  2. Input of the screen: IA_Map_* actions in /Game/30-Game_Settings/Input/Actions/Screen, their keys in
     IMC_Screen, their Action.Map.* tags in DA_InputMapping_Screen.
  3. BP_ShipScreen shows the Deck Map Screen (C++ class) at 3x resolution.
Config/DefaultGame.ini already points Project Settings > Deck Map at DA_ShipMap_Ship and WBP_QuestJournal.

Every step is independent: failures are listed at the end (Output Log, LogPython, prefix [deckmap]).
"""
import os
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

MAP_DIR = "/Game/30-Game_Settings/Data/ShipMap"
PLAN_FILE = "Docs/ShipMap/ship-plan.json"  # relative to the project folder
INPUT_DIR = "/Game/30-Game_Settings/Input/Actions/Screen"
IMC_SCREEN = "/Game/30-Game_Settings/Input/IMC_Screen"
DA_INPUT_SCREEN = "/Game/20-Blueprints/Context/Data/InputMapping/DA_InputMapping_Screen"
BP_SCREEN = "/Game/20-Blueprints/BP_ShipScreen"

report = []
failures = []


def log(msg):
    unreal.log("[deckmap] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[deckmap] ! " + msg)
    failures.append(msg)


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
    fail("tag container %s could not be built (tags missing in Config/Tags?)" % (names,))
    return unreal.GameplayTagContainer()


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built" % name)
    return unreal.GameplayTag()


def setp(obj, name, value):
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as exc:
        fail("cannot set %s.%s: %s" % (type(obj).__name__, name, exc))
        return False


def save(asset):
    if asset and not DRY:
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)


def make_data_asset(directory, name, cls):
    path = "%s/%s" % (directory, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.load_asset(path)
        if not OVERWRITE:
            log("  = %s exists: settings refreshed and plan re-imported" % path)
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


# --------------------------------------------------------------------------------------------
# 1. Maps
# --------------------------------------------------------------------------------------------
# Overview room id -> zones. Best fits for the Dispatch zones (dispatch_content.py); change freely.
SHIP_ROOM_ZONES = {
    "cmd": ["Zone.Command"],
    "base": ["Zone.Command.ControlRoom", "Zone.Security"],
    "prom": ["Zone.Passenger", "Zone.Passenger.Restaurant"],
    "atr": ["Zone.Passenger.Atrium"],
    "casino": ["Zone.Passenger.Shops"],
    "suites": ["Zone.Passenger.Suites"],
    "quart": ["Zone.Quarter", "Zone.Medbay", "Zone.Food.Storeroom"],
    "hub": ["Zone.Neutral"],
    "serres": ["Zone.Food.Hydroponics"],
    "v_cuis": ["Zone.Food.Kitchen", "Zone.Food.ColdStorage"],
    "sst": ["Zone.Technical.Substation", "Zone.Technical.Workshop"],
    "svc": ["Zone.Technical.Ducts"],
    "cargo": ["Zone.Cargo"],
    "reac": ["Zone.Engine"],
    "ligne": ["Zone.Metro.Line1"],
    "g_cen": ["Zone.Metro"],
}

QUARTERS_DECK_ZONES = {
    "pg": "Zone.Quarter.Station",
    "p0": "Zone.Quarter.Tech",
    "p1": "Zone.Quarter.Deck1",
    "p2": "Zone.Quarter.Deck2",
    "p3": "Zone.Quarter.Deck3",
}

QUARTERS_ROOM_ZONES = {
    "jardin": ["Zone.Quarter.Hub"],
    "ring1": ["Zone.Quarter.Hub"],
    "esc": ["Zone.Quarter.Stairs"],
    "infi": ["Zone.Medbay", "Zone.Medbay.Pharmacy"],
    "voie": ["Zone.Metro.Line1"],
    "quai": ["Zone.Quarter.Station"],
}


def build_map(name, title, overview, room_zones, deck_zones, detail_maps):
    asset = make_data_asset(MAP_DIR, name, unreal.DeckMapDefinition)
    if not asset:
        return None
    setp(asset, "display_name", game_text.text(title))
    fp = unreal.FilePath()
    fp.set_editor_property("file_path", PLAN_FILE)
    setp(asset, "plan_file", fp)
    setp(asset, "import_overview", overview)
    setp(asset, "room_zones", {unreal.Name(k): tags(*v) for k, v in room_zones.items()})
    setp(asset, "deck_zones", {unreal.Name(k): tag(v) for k, v in deck_zones.items()})
    if detail_maps:
        setp(asset, "room_detail_maps", {unreal.Name(k): v for k, v in detail_maps.items() if v})
    if overview:
        # Overview sections are schematic: no world mapping.
        setp(asset, "has_world_mapping", False)
        # Long ship: seen almost side-on so it fills the screen.
        setp(asset, "override_camera", True)
        setp(asset, "camera_yaw", -4.0)
        setp(asset, "camera_pitch", 55.0)
    plan = os.path.join(unreal.Paths.project_dir(), PLAN_FILE)
    if not os.path.exists(plan):
        fail("plan file not found: %s" % plan)
    elif not DRY:
        asset.import_from_plan_file()
    save(asset)
    log("  + %s (%d decks, %d links)" % (name, len(asset.get_editor_property("decks")), len(asset.get_editor_property("links"))))
    return asset


def build_maps():
    log("Maps")
    quarters = build_map("DA_ShipMap_Quarters", "Quartiers d'équipage", False, QUARTERS_ROOM_ZONES, QUARTERS_DECK_ZONES, None)
    build_map("DA_ShipMap_Ship", "Vaisseau", True, SHIP_ROOM_ZONES, {}, {"quart": quarters})


# --------------------------------------------------------------------------------------------
# 2. Input of the screen
# --------------------------------------------------------------------------------------------
# asset, value type, tag, keys, events
# Keys work on AZERTY and QWERTY (arrows, page up/down, Tab, Enter, Backspace, T, mouse wheel).
INPUTS = [
    ("IA_Map_RotateLeft", "BOOLEAN", "Action.Map.RotateLeft", ["Left"], ["TRIGGERED"]),
    ("IA_Map_RotateRight", "BOOLEAN", "Action.Map.RotateRight", ["Right"], ["TRIGGERED"]),
    ("IA_Map_ZoomIn", "BOOLEAN", "Action.Map.ZoomIn", ["Up"], ["TRIGGERED"]),
    ("IA_Map_ZoomOut", "BOOLEAN", "Action.Map.ZoomOut", ["Down"], ["TRIGGERED"]),
    ("IA_Map_Zoom", "AXIS1D", "Action.Map.Zoom", ["MouseWheelAxis"], ["TRIGGERED"]),
    ("IA_Map_DeckUp", "BOOLEAN", "Action.Map.DeckUp", ["PageUp"], ["STARTED"]),
    ("IA_Map_DeckDown", "BOOLEAN", "Action.Map.DeckDown", ["PageDown"], ["STARTED"]),
    ("IA_Map_ToggleAllDecks", "BOOLEAN", "Action.Map.ToggleAllDecks", ["T"], ["STARTED"]),
    ("IA_Map_NextTarget", "BOOLEAN", "Action.Map.NextTarget", ["Tab"], ["STARTED"]),
    ("IA_Map_Confirm", "BOOLEAN", "Action.Map.Confirm", ["Enter"], ["STARTED"]),
    ("IA_Map_Back", "BOOLEAN", "Action.Map.Back", ["BackSpace"], ["STARTED"]),
]


def make_key(name):
    k = unreal.Key()
    k.set_editor_property("key_name", name)
    return k


def build_input():
    log("Input")
    imc = unreal.load_asset(IMC_SCREEN)
    da = unreal.load_asset(DA_INPUT_SCREEN)
    if not imc:
        fail("missing %s" % IMC_SCREEN)
    if not da:
        fail("missing %s" % DA_INPUT_SCREEN)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    existing_keys = set()
    if imc:
        for m in imc.get_editor_property("mappings"):
            action = m.get_editor_property("action")
            existing_keys.add((action.get_name() if action else "", str(m.get_editor_property("key").get_editor_property("key_name"))))

    for (name, value_type, tag_name, keys, events) in INPUTS:
        path = "%s/%s" % (INPUT_DIR, name)
        if DRY:
            log("  + would set up %s" % path)
            continue
        action = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
        if not action:
            try:
                action = tools.create_asset(name, INPUT_DIR, unreal.InputAction, unreal.InputAction_Factory())
            except Exception as exc:
                fail("could not create %s: %s" % (path, exc))
                continue
        setp(action, "value_type", getattr(unreal.InputActionValueType, value_type))
        save(action)

        if imc:
            for key in keys:
                if (name, key) not in existing_keys:
                    try:
                        imc.map_key(action, make_key(key))
                    except Exception as exc:
                        fail("could not map %s on %s: %s" % (key, name, exc))
        if da:
            try:
                da.set_tag_mapping(action, tag(tag_name), [getattr(unreal.TriggerEvent, e) for e in events])
            except Exception as exc:
                fail("could not add %s to %s: %s" % (tag_name, DA_INPUT_SCREEN, exc))
        log("  + %s -> %s (%s)" % (name, tag_name, ", ".join(keys)))

    if imc:
        save(imc)
    if da:
        save(da)


# --------------------------------------------------------------------------------------------
# 3. Screen
# --------------------------------------------------------------------------------------------
def build_screen():
    log("Screen")
    bp = unreal.load_asset(BP_SCREEN)
    if not bp:
        fail("missing %s" % BP_SCREEN)
        return
    if DRY:
        log("  + would set BP_ShipScreen to the Deck Map Screen")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    setp(cdo, "default_widget_class", unreal.DeckMapScreenWidget.static_class())
    setp(cdo, "resolution_scale", 3.0)
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    except Exception as exc:
        fail("compile BP_ShipScreen: %s" % exc)
    save(bp)
    log("  + BP_ShipScreen: Deck Map Screen, resolution x3 (old widget WBP_ScreenShip kept in the project)")


def main():
    for step in (build_maps, build_input, build_screen):
        try:
            step()
        except Exception as exc:
            fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[deckmap] ! " + f)


main()
