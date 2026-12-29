"""Unreal console: py metro_content.py [--dry] [--overwrite]

Creates the DATA of the ship's metro network (no level is touched):
  /Game/30-Game_Settings/Data/Metro/DA_MetroNetwork_Ship   stations, line, tracks, trains

It follows the ship plan (Docs/ShipMap/ship-plan.json): the six stations of the overview deck
(g_pro, g_pas, g_cen, g_ser, g_tec, g_mot) and the five metro links l91..l95, whose ids are kept
so the maps show the tracks' state. Gates of the plan become:
  - "Gare des Quartiers réparée"  -> g_cen starts dormant (restart it at its console)
  - "Aiguillage (badge)"          -> branch Shortcut.Metro.Switch on l94
  - "Énergie principale"          -> branch Shortcut.Metro.MainPower on l91 and l95, g_mot dormant
Config/DefaultGame.ini already points Project Settings > Game > Metro at this asset.

Then, in the levels (by hand, a minute per line): on the line actor's Metro Line component set
Line Id = l1; on each placed station set Station Id (g_cen for the quarters station...); on each
train head's Spline Follower set Train Id (rame_a, rame_b). Add a Metro Service Panel (role
Station Console) on each station console and one (role Train Repair) on each train's hatch,
and Metro Announcer components where the platform speakers are.
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DIRECTORY = "/Game/30-Game_Settings/Data/Metro"
ASSET = "DA_MetroNetwork_Ship"

report = []
failures = []


def log(msg):
    unreal.log("[metro] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[metro] ! " + msg)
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
    fail("gameplay tag %s could not be built (is it in Config/Tags/Metro.ini?)" % name)
    return unreal.GameplayTag()


# --------------------------------------------------------------------------------------------
# The network. Change freely and run again with --overwrite.
# --------------------------------------------------------------------------------------------
# id, name, zone, dormant at start
STATIONS = [
    ("g_pro", "Gare Proue", "Zone.Command", False),
    ("g_pas", "Gare Promenade", "Zone.Passenger", False),
    ("g_cen", "Gare centrale", "Zone.Quarter.Station", True),
    ("g_ser", "Gare Serres", "Zone.Food", False),
    ("g_tec", "Gare Technique", "Zone.Technical", False),
    ("g_mot", "Terminus Moteurs", "Zone.Engine", True),
]

LINES = [
    ("l1", "Ligne 1", (0.95, 0.55, 0.1), ["g_pro", "g_pas", "g_cen", "g_ser", "g_tec", "g_mot"]),
]

# id (= plan link), line, a, b, tunnel zone, ride minutes, branch tag, hint while locked
SEGMENTS = [
    ("l91", "l1", "g_pro", "g_pas", "Zone.Metro.Line1.Tunnel1", 3.0, "Shortcut.Metro.MainPower", "Énergie principale"),
    ("l92", "l1", "g_pas", "g_cen", "Zone.Metro.Line1.Tunnel2", 2.0, "", ""),
    ("l93", "l1", "g_cen", "g_ser", "Zone.Metro.Line1.Tunnel3", 2.0, "", ""),
    ("l94", "l1", "g_ser", "g_tec", "Zone.Metro.Line1.Tunnel4", 3.0, "Shortcut.Metro.Switch", "Aiguillage (badge)"),
    ("l95", "l1", "g_tec", "g_mot", "Zone.Metro.Line1.Tunnel5", 4.0, "Shortcut.Metro.MainPower", "Énergie principale"),
]

# id, name, line, breakdown chance per game hour
TRAINS = [
    ("rame_a", "Rame A", "l1", 0.04),
    ("rame_b", "Rame B", "l1", 0.04),
]


def build():
    path = "%s/%s" % (DIRECTORY, ASSET)
    if unreal.EditorAssetLibrary.does_asset_exist(path) and not OVERWRITE:
        log("= %s exists (use --overwrite to rebuild)" % path)
        return
    if DRY:
        log("+ would create %s" % path)
        return
    asset = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not asset:
        factory = unreal.DataAssetFactory()
        try:
            factory.set_editor_property("data_asset_class", unreal.MetroNetworkDefinition)
        except Exception:
            pass
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ASSET, DIRECTORY, unreal.MetroNetworkDefinition, factory)
    if not asset:
        fail("could not create %s" % path)
        return

    stations = []
    for (sid, name, zone, dormant) in STATIONS:
        s = unreal.MetroStationDef()
        setp(s, "Id", unreal.Name(sid))
        setp(s, "Name", game_text.text(name))
        setp(s, "Zone", tag(zone))
        setp(s, "MapRoomId", unreal.Name(sid))
        setp(s, "bStartsDormant", dormant)
        stations.append(s)
    setp(asset, "Stations", stations)

    lines = []
    for (lid, name, color, order) in LINES:
        line = unreal.MetroLineDef()
        setp(line, "Id", unreal.Name(lid))
        setp(line, "Name", game_text.text(name))
        setp(line, "Color", unreal.LinearColor(color[0], color[1], color[2], 1.0))
        setp(line, "Stations", [unreal.Name(x) for x in order])
        lines.append(line)
    setp(asset, "Lines", lines)

    segments = []
    for (gid, lid, a, b, zone, minutes, branch, hint) in SEGMENTS:
        seg = unreal.MetroSegmentDef()
        setp(seg, "Id", unreal.Name(gid))
        setp(seg, "Line", unreal.Name(lid))
        setp(seg, "StationA", unreal.Name(a))
        setp(seg, "StationB", unreal.Name(b))
        setp(seg, "Zone", tag(zone))
        setp(seg, "RideMinutes", minutes)
        setp(seg, "BranchTag", tag(branch))
        setp(seg, "LockedHint", game_text.text(hint))
        segments.append(seg)
    setp(asset, "Segments", segments)

    trains = []
    for (tid, name, lid, chance) in TRAINS:
        t = unreal.MetroTrainDef()
        setp(t, "Id", unreal.Name(tid))
        setp(t, "Name", game_text.text(name))
        setp(t, "Line", unreal.Name(lid))
        setp(t, "BreakdownChancePerHour", chance)
        trains.append(t)
    setp(asset, "Trains", trains)

    unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
    log("+ %s (%d stations, %d tracks, %d trains)" % (path, len(stations), len(segments), len(trains)))


def main():
    try:
        build()
    except Exception as exc:
        fail("build failed: %s" % exc)
    log("Done: %d problem(s)%s." % (len(failures), " (dry run)" if DRY else ""))


main()
