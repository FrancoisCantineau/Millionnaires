"""Second pass on L_QuarterRoom1_Etendu (the copy only; L_QuarterRoom1 is never touched).

Removes the hull pieces that still have geometry inside the stage 0 footprint (checked on the mesh
vertices, not on the bounds), and replaces the closed static west door (SM_Door_A_Static) by an
AShipDoor with the animated Galaxy round door, so the quarters reach QR1 without a jump.
Appends what it did to Docs/Quarters/qr1-etendu-retraits.json ("pass2").
"""
import json
import os

import unreal

DST = "/Game/40-Levels/Testing/Rooms/Quarter/L_QuarterRoom1_Etendu"
REMOVE = {
    "Ceiling_A_Long115": "coque extÃ©rieure d'un seul tenant (SM_Custom_Exterior_Shell_A) : gÃ©omÃ©trie x -116..-54 m dans l'emprise",
    "Ceiling_A_Long56": "panneau de coque vertical Ã  x -21 m",
    "Ceiling_A_Long153": "panneau de coque vertical Ã  x -20.6 m",
    "Ceiling_A_Long157": "panneau de coque vertical Ã  x -20.6 m",
    "SM_Pipe_Medium_B122": "tuyau extÃ©rieur x -23.5..-22.5 m, pont p3",
    "SM_Pipe_Medium_B128": "tuyau extÃ©rieur x -23.5..-22.5 m, pont p3",
    "SM_Pipe_Medium_B148": "tuyau extÃ©rieur x -23.5..-22.5 m, pont p3",
    "SM_Pipe_Medium_B154": "tuyau extÃ©rieur x -23.5..-22.5 m, pont p3",
    "SM_Wall_High_45_Medium_A47": "mur de coque Ã  x -19.3 m",
    "Door_A_Static2": "porte ronde ouest fermÃ©e et statique, remplacÃ©e par une AShipDoor",
}
DOOR_LABEL = "QR1_WestDoor"
SK_DOOR = "/Game/Galaxy/Meshes/Architecture/Doors/Animated/SK_Door_A/SK_Door_A"
ANIM = "/Game/Galaxy/Meshes/Architecture/Doors/Animated/SK_Door_A/A_Door_A_Anim"

here = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(here, "..", "..", "..", "Docs", "Quarters", "qr1-etendu-retraits.json"))
eal = unreal.EditorAssetLibrary


def log(m):
    unreal.log_warning("[qr1_pass2] %s" % m)


def main():
    unreal.EditorLoadingAndSavingUtils.load_map(DST)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    acts = {a.get_actor_label(): a for a in sub.get_all_level_actors()}
    rep = {"removed": [], "added": []}
    door_tf = None
    for lab, why in REMOVE.items():
        a = acts.get(lab)
        if a is None:
            continue
        o, e = a.get_actor_bounds(False)
        m = a.static_mesh_component.static_mesh.get_name() if isinstance(a, unreal.StaticMeshActor) else None
        if lab == "Door_A_Static2":
            door_tf = (a.get_actor_location(), a.get_actor_rotation())
        rep["removed"].append({"label": lab, "mesh": m, "reason": why,
                               "bounds_cm": [round(v, 1) for v in (o.x - e.x, o.y - e.y, o.z - e.z, o.x + e.x, o.y + e.y, o.z + e.z)]})
        sub.destroy_actor(a)
    if door_tf is not None and DOOR_LABEL not in acts:
        loc, rot = door_tf
        # Passage along the actor X (west-east); the round leaf keeps the static door's exact world transform.
        d = sub.spawn_actor_from_class(unreal.ShipDoor, unreal.Vector(loc.x, loc.y, 0.0), unreal.Rotator(0.0, 0.0, rot.yaw + 90.0))
        d.set_actor_label(DOOR_LABEL)
        mesh = d.get_editor_property("door_mesh")
        sk = eal.load_asset(SK_DOOR)
        try:
            mesh.set_skeletal_mesh_asset(sk)
        except Exception:
            mesh.set_editor_property("skeletal_mesh_asset", sk)
        mesh.set_editor_property("relative_location", unreal.Vector(0.0, 0.0, loc.z))
        mesh.set_editor_property("relative_rotation", unreal.Rotator(0.0, 0.0, -90.0))
        d.set_editor_property("open_animation", eal.load_asset(ANIM))
        blk = d.get_editor_property("blocker")
        blk.set_editor_property("box_extent", unreal.Vector(30.0, 185.0, 150.0))
        blk.set_editor_property("relative_location", unreal.Vector(-30.0, 0.0, 150.0))
        trig = d.get_editor_property("trigger")
        trig.set_editor_property("box_extent", unreal.Vector(220.0, 160.0, 150.0))
        trig.set_editor_property("relative_location", unreal.Vector(-30.0, 0.0, 150.0))
        d.set_editor_property("auto_open", True)
        d.set_editor_property("only_players", False)
        d.set_editor_property("power_cut_behavior", unreal.ShipDoorPowerCut.FREEZE)
        d.tags = [unreal.Name("Stage0_QR1Door")]
        dl = d.get_actor_location()
        rep["added"].append({"label": DOOR_LABEL, "class": "ShipDoor", "loc": [dl.x, dl.y, dl.z],
                             "yaw": d.get_actor_rotation().yaw, "mesh": "SK_Door_A + A_Door_A_Anim"})
    unreal.EditorLoadingAndSavingUtils.save_map(world, DST)
    unreal.EditorLoadingAndSavingUtils.load_map(DST)
    rep["copy_actor_count_after"] = len(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
    data = json.load(open(OUT, encoding="utf-8"))
    data["pass2"] = rep
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1, ensure_ascii=False)
    log("removed %d, added %d, count %d" % (len(rep["removed"]), len(rep["added"]), rep["copy_actor_count_after"]))


main()
