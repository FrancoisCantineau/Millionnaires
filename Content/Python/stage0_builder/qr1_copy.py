"""Makes L_QuarterRoom1_Etendu: a copy of L_QuarterRoom1 without the west part of its exterior hull
(actors of the Outliner folder "Exterior" whose bounds centre is west of x = -19 m, local), which
occupies the footprint of the stage 0 quarters. The original level is not modified.
Then points the LevelInstance of L_TestProcedural1 to the copy (same transform).

Writes the removed actors list to Docs/Quarters/qr1-etendu-retraits.json.
"""
import json
import os

import unreal

SRC = "/Game/40-Levels/Testing/Rooms/Quarter/L_QuarterRoom1"
DST = "/Game/40-Levels/Testing/Rooms/Quarter/L_QuarterRoom1_Etendu"
MAP = "/Game/40-Levels/Testing/L_TestProcedural1"
CUT_X = -1900.0
# Stage 0 footprint (local cm) used for the final check.
FOOT = (-17500.0, -6600.0, -1930.0, 6000.0)   # x0, y0, x1, y1
FOOT_Z = (-1200.0, 1600.0)

eal = unreal.EditorAssetLibrary
here = os.path.dirname(os.path.abspath(__file__))
DOCS = os.path.normpath(os.path.join(here, "..", "..", "..", "Docs", "Quarters"))
OUT = os.path.join(DOCS, "qr1-etendu-retraits.json")


def log(m):
    unreal.log_warning("[qr1_copy] %s" % m)


def actors():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()


def bounds(a):
    o, e = a.get_actor_bounds(False)
    return (o.x - e.x, o.y - e.y, o.z - e.z, o.x + e.x, o.y + e.y, o.z + e.z)


def main():
    rep = {}
    if not eal.does_asset_exist(DST):
        ok = eal.duplicate_asset(SRC, DST)
        log("duplicate -> %s" % ok)
    unreal.EditorLoadingAndSavingUtils.load_map(SRC)
    src = actors()
    rep["source_actor_count"] = len(src)
    # Folders are read in the source (the copy's actors may not resolve them in a commandlet).
    targets = set()
    for a in src:
        if str(a.get_folder_path()).startswith("Exterior"):
            b = bounds(a)
            if (b[0] + b[3]) * 0.5 < CUT_X:
                targets.add(a.get_actor_label())
    rep["source_folder_sample"] = sorted(set(str(a.get_folder_path()) for a in src))[:40]
    unreal.EditorLoadingAndSavingUtils.load_map(DST)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    acts = actors()
    rep["copy_actor_count_before"] = len(acts)
    removed = []
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in acts:
        folder = str(a.get_folder_path())
        b = bounds(a)
        if a.get_actor_label() in targets:
            m = None
            if isinstance(a, unreal.StaticMeshActor) and a.static_mesh_component.static_mesh:
                m = a.static_mesh_component.static_mesh.get_name()
            removed.append({"label": a.get_actor_label(), "class": a.get_class().get_name(), "mesh": m, "folder": folder,
                            "bounds_cm": [round(v, 1) for v in b]})
            sub.destroy_actor(a)
    rep["removed"] = removed
    unreal.EditorLoadingAndSavingUtils.save_map(world, DST)
    # Check: what of the copy remains in the stage 0 footprint
    unreal.EditorLoadingAndSavingUtils.load_map(DST)
    left = []
    for a in actors():
        b = bounds(a)
        if b[3] - b[0] > 50000 or b[4] - b[1] > 50000:
            continue      # sky spheres and the like
        if b[3] > FOOT[0] and b[0] < FOOT[2] and b[4] > FOOT[1] and b[1] < FOOT[3] and b[5] > FOOT_Z[0] and b[2] < FOOT_Z[1]:
            left.append({"label": a.get_actor_label(), "class": a.get_class().get_name(), "folder": str(a.get_folder_path()),
                         "bounds_cm": [round(v, 1) for v in b]})
    rep["copy_actor_count_after"] = len(actors())
    rep["left_in_footprint"] = left
    # Point the LevelInstance of the test map to the copy.
    unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    done = False
    for a in actors():
        if a.get_class().get_name() == "LevelInstance":
            wa = str(a.get_editor_property("world_asset"))
            if "L_QuarterRoom1" in wa:
                loc = a.get_actor_location()
                rep["instance_before"] = {"world": wa, "loc": [loc.x, loc.y, loc.z]}
                new = eal.load_asset(DST)
                a.set_editor_property("world_asset", new)
                loc = a.get_actor_location()
                rep["instance_after"] = {"world": str(a.get_editor_property("world_asset")), "loc": [loc.x, loc.y, loc.z]}
                done = True
    rep["instance_switched"] = done
    if done:
        unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1, ensure_ascii=False)
    log("removed %d, left in footprint %d, switched %s" % (len(removed), len(left), done))


main()

