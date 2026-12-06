"""Building pieces: floors, walls with openings, doors, lamps, elevators, stairs.

Walls use the Galaxy Type_D tall panels (length along +X, 40 cm thick behind their finished
face, 300 cm tall). A wall is described by its line (the finished face), the side it faces
(its normal) and its openings; the thickness always goes to the back, so rooms keep their
exact inside size.
"""
import math

import unreal

from . import kit

PANEL = "SM_Wall_Tall_Medium_A"       # 200 x 40 x 300
PANEL_LEN = 200.0
PANEL_H = 300.0
FRAME_B = "SM_Door_B_Frame_A"         # 400 x 40 x 300, cabin door frame
FRAME_B_LEN = 400.0
GLASS_PANEL = "SM_Wall_Plain_B"       # 300 x 40 x 230, used with a glass material
GLASS_MAT = "MI_Glass_02_Command_Center_Low_Reflections"
FLOOR = "SM_Floor_4x4_A"              # 400 x 400 x 10, pivot on the x-min edge, centred in y, top at z = 0
FLOOR_TILE = 400.0
FLOOR_MAT = "MI_Large_Panel_Gray"      # darker deck plating outside the lived-in rooms
INSERT_H = 230.0                      # Galaxy wall modules (Wall_Pipes, Wall_Tech, Feature_Display)


def _dsign(axis, n):
    """Direction (+1 / -1 along the wall axis) the panels run for a face normal sign n."""
    return n if axis == "x" else -n


def _loc(axis, fixed, s, z):
    return (s, fixed, z) if axis == "x" else (fixed, s, z)


def _normal(axis, n):
    return (0.0, float(n)) if axis == "x" else (float(n), 0.0)


def strip(P, axis, fixed, s0, s1, z, height, n, mesh=PANEL, base_len=PANEL_LEN, base_h=PANEL_H,
          material=None, thick=1.0, label="Wall", max_piece=None):
    """Panels covering [s0, s1] x [z, z + height] on one wall line."""
    length = s1 - s0
    if length < 1.0 or height < 1.0:
        return []
    piece = max_piece or base_len
    count = max(1, int(round(length / piece)))
    seg = length / count
    nx, ny = _normal(axis, n)
    yaw = kit.yaw_for_normal(nx, ny)
    d = _dsign(axis, n)
    out = []
    for i in range(count):
        a = s0 + i * seg
        b = a + seg
        pivot = a if d > 0 else b
        out.append(P.mesh(mesh, _loc(axis, fixed, pivot, z), yaw, (seg / base_len, thick, height / base_h),
                          label=label, material=material))
    return out


def wall(P, axis, fixed, s0, s1, z, height, n, cuts=(), label="Wall"):
    """A wall line with openings.

    cuts: dicts with s0, s1 and kind:
      'gap'    : open from z to z + top (default 300), wall above
      'frame'  : Galaxy Door_B frame (400 long, 300 tall), wall above; returns its centre for a door
      'window' : sill up to 'sill', glass up to 'top' (material 'glass'), wall above
      'insert' : a kit wall module ('mesh', 'len' long, 230 tall, face on the wall line) replacing
                 the panel, wall above
    Returns the list of frame centres (s, ...) in wall order.
    """
    frames = []
    cursor = s0
    for c in sorted(cuts, key=lambda c: c["s0"]):
        strip(P, axis, fixed, cursor, c["s0"], z, height, n, label=label)
        top = c.get("top", PANEL_H)
        kind = c.get("kind", "gap")
        if kind == "frame":
            strip(P, axis, fixed, c["s0"], c["s1"], z, PANEL_H, n, mesh=FRAME_B, base_len=FRAME_B_LEN, label="DoorFrame")
            frames.append((c["s0"] + c["s1"]) * 0.5)
            top = PANEL_H
        elif kind == "window":
            sill = c.get("sill", 90.0)
            strip(P, axis, fixed, c["s0"], c["s1"], z, sill, n, label=label)
            strip(P, axis, fixed, c["s0"], c["s1"], z + sill, top - sill, n, mesh=GLASS_PANEL, base_len=300.0, base_h=230.0,
                  material=c.get("glass", GLASS_MAT), thick=0.25, label=c.get("glass_label", "Glass"), max_piece=300.0)
        elif kind == "insert":
            strip(P, axis, fixed, c["s0"], c["s1"], z, INSERT_H, n, mesh=c["mesh"], base_len=c["len"], base_h=INSERT_H,
                  label="Insert", max_piece=c["len"])
            top = INSERT_H
        if height - top > 1.0:
            strip(P, axis, fixed, c["s0"], c["s1"], z + top, height - top, n, label=label + "Top")
        cursor = c["s1"]
    strip(P, axis, fixed, cursor, s1, z, height, n, label=label)
    return frames


def room_walls(P, x0, x1, y0, y1, z, height, skip=(), cuts=None, label="Wall"):
    """Four walls facing inward around the box [x0, x1] x [y0, y1]. cuts: {'n','s','e','w': [...]}."""
    cuts = cuts or {}
    out = {}
    if "s" not in skip:
        out["s"] = wall(P, "x", y0, x0, x1, z, height, +1, cuts.get("s", ()), label)
    if "n" not in skip:
        out["n"] = wall(P, "x", y1, x0, x1, z, height, -1, cuts.get("n", ()), label)
    if "w" not in skip:
        out["w"] = wall(P, "y", x0, y0, y1, z, height, +1, cuts.get("w", ()), label)
    if "e" not in skip:
        out["e"] = wall(P, "y", x1, y0, y1, z, height, -1, cuts.get("e", ()), label)
    return out


def floor(P, x0, x1, y0, y1, z, ceiling=False, mesh=FLOOR, label=None, material=None):
    """Tiles [x0, x1] x [y0, y1]; floor top at z, or ceiling underside at z (tile flipped)."""
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    if material is None and not ceiling and P.remap:
        material = FLOOR_MAT
    nx = max(1, int(math.ceil((x1 - x0) / FLOOR_TILE - 0.01)))
    ny = max(1, int(math.ceil((y1 - y0) / FLOOR_TILE - 0.01)))
    tx = (x1 - x0) / nx
    ty = (y1 - y0) / ny
    out = []
    for i in range(nx):
        for j in range(ny):
            loc = (x0 + i * tx, y0 + (j + 0.5) * ty, z)
            out.append(P.mesh(mesh, loc, 0.0, (tx / FLOOR_TILE, ty / FLOOR_TILE, 1.0), roll=180.0 if ceiling else 0.0,
                              label=label or ("Ceiling" if ceiling else "Floor"), material=material, shadow=not ceiling,
                              remap=None if ceiling else False))
    return out


# ---------------------------------------------------------------------------
# Doors
# ---------------------------------------------------------------------------

def door(P, axis, fixed, s, z, n, kind="cabin", zone="", floor_index=-1, locked=False, auto=True,
         power="FREEZE", label="Door"):
    """AShipDoor centred in a wall opening. Passage along the wall normal.

    kind 'cabin'    : Galaxy Door_B leaf sliding in its frame (frame placed by wall()).
    kind 'elevator' : Galaxy elevator landing door (skeletal + animation).
    kind 'hatch'    : Galaxy round Door_A (skeletal + animation) in its round frame, scaled 0.65.
    """
    nx, ny = _normal(axis, n)
    # Door centre: middle of the wall thickness (40 cm behind the face).
    cx, cy, cz = _loc(axis, fixed, s, z)
    cx -= nx * 20.0
    cy -= ny * 20.0
    yaw = math.degrees(math.atan2(ny, nx))
    d = P.spawn(unreal.ShipDoor, (cx, cy, cz), yaw, label)
    if d is None:
        return None
    leaf = d.get_editor_property("leaf")
    mesh = d.get_editor_property("door_mesh")
    if kind == "cabin":
        leaf.set_static_mesh(kit.asset("SM_Door_B_Static"))
        kit.set_rel(leaf, (-20.0, -200.0, 0.0), 90.0)
        d.set_editor_property("leaf_open_offset", unreal.Vector(0.0, 185.0, 0.0))
    elif kind == "elevator":
        kit.set_skeletal(mesh, kit.asset("SK_Elevator_Door_A"))
        kit.set_rel(mesh, (0.0, 0.0, 0.0), 90.0)
        d.set_editor_property("open_animation", kit.asset("A_Elevator_Door_A_Anim"))
        trig = d.get_editor_property("trigger")
        trig.set_editor_property("box_extent", unreal.Vector(200.0, 120.0, 120.0))
        blk = d.get_editor_property("blocker")
        blk.set_editor_property("box_extent", unreal.Vector(15.0, 110.0, 120.0))
        kit.set_rel(blk, (0.0, 0.0, 120.0))
    elif kind == "hatch":
        s65 = 1.0
        kit.set_skeletal(mesh, kit.asset("SK_Door_A"))
        kit.set_rel(mesh, (-50.0 * s65, 0.0, 215.0 * s65), 90.0, (s65, s65, s65))
        d.set_editor_property("open_animation", kit.asset("A_Door_A_Anim"))
        blk = d.get_editor_property("blocker")
        blk.set_editor_property("box_extent", unreal.Vector(20.0, 200.0, 200.0))
        kit.set_rel(blk, (0.0, 0.0, 200.0))
        # Frame: Door_A frame is 1000 wide along X with its face toward -Y/+Y; centre of the round opening at its pivot.
        fyaw = kit.yaw_for_normal(nx, ny)
        # In front of the wall face (the door itself sits in the wall thickness).
        P.mesh("SM_Door_A_Frame_A", (cx + nx * 36.0, cy + ny * 36.0, cz + 215.0 * s65), fyaw, (s65, s65, s65), label="HatchFrame",
               material="MI_Large_Panel_Metal_Dark")
    d.set_editor_property("auto_open", bool(auto))
    d.set_editor_property("start_locked", bool(locked))
    d.set_editor_property("only_players", False)
    d.set_editor_property("power_cut_behavior", getattr(unreal.ShipDoorPowerCut, power))
    d.set_editor_property("zone_type", kit.tag(zone))
    d.set_editor_property("floor", int(floor_index))
    return d


# ---------------------------------------------------------------------------
# Lamps
# ---------------------------------------------------------------------------

LAMP_MESH = "SM_Light_C"      # industrial bar lamp hanging 56 cm under its pivot, emissive on slot 1
LAMP_DROP = 56.0
LAMP_EMISSIVE_SLOT = 1
WALL_LAMP_MESH = "SM_Pin_Light_C"


def spot_lamp(P, loc, zone, floor_index, config, intensity=220.0, radius=650.0, temp=3600.0, outer=60.0,
              shadows=False, mesh=LAMP_MESH, mesh_scale=1.0, start_on=True, label="Lamp", yaw=0.0):
    if mesh == LAMP_MESH:
        loc = (loc[0], loc[1], loc[2] - 7.0 * mesh_scale)   # mesh top flush with the ceiling
    a = P.spawn(unreal.ShipSpotLamp, loc, yaw, label)
    if a is None:
        return None
    lm = a.get_editor_property("light_mesh")
    if mesh:
        lm.set_static_mesh(kit.asset(mesh))
        kit.set_rel(lm, scale=(mesh_scale, mesh_scale, mesh_scale))
    sp = a.get_editor_property("spot")
    sp.set_editor_property("intensity", float(intensity))
    sp.set_editor_property("attenuation_radius", float(radius))
    sp.set_editor_property("outer_cone_angle", float(outer))
    sp.set_editor_property("inner_cone_angle", float(outer) * 0.35)
    sp.set_editor_property("temperature", float(temp))
    sp.set_editor_property("use_temperature", True)
    sp.set_editor_property("cast_shadows", bool(shadows))
    sp.set_editor_property("source_radius", 8.0)
    if mesh:
        # The light sits inside the lamp shade: start it just under the mesh.
        kit.set_rel(sp, (0.0, 0.0, -(LAMP_DROP + 2.0) * mesh_scale if mesh == LAMP_MESH else -5.0))
        if mesh == LAMP_MESH:
            a.set_editor_property("emissive_material_slot", LAMP_EMISSIVE_SLOT)
        sp.set_editor_property("relative_rotation", unreal.Rotator(roll=0.0, pitch=-90.0, yaw=0.0))
    _lamp_common(a, zone, floor_index, config, start_on)
    return a


def point_lamp(P, loc, zone, floor_index, config, intensity=40.0, radius=450.0, temp=3000.0, shadows=False,
               mesh=WALL_LAMP_MESH, start_on=True, color=None, label="PointLamp", yaw=0.0):
    a = P.spawn(unreal.ShipPointLamp, loc, yaw, label)
    if a is None:
        return None
    lm = a.get_editor_property("light_mesh")
    if mesh:
        lm.set_static_mesh(kit.asset(mesh))
    pt = a.get_editor_property("point")
    pt.set_editor_property("intensity", float(intensity))
    pt.set_editor_property("attenuation_radius", float(radius))
    pt.set_editor_property("cast_shadows", bool(shadows))
    if color is not None:
        pt.set_editor_property("use_temperature", False)
        pt.set_editor_property("light_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
    else:
        pt.set_editor_property("temperature", float(temp))
        pt.set_editor_property("use_temperature", True)
    _lamp_common(a, zone, floor_index, config, start_on)
    return a


def _lamp_common(a, zone, floor_index, config, start_on):
    a.set_editor_property("zone_type", kit.tag(zone))
    a.set_editor_property("floor", int(floor_index))
    a.set_editor_property("lamp_config_asset", config)
    a.set_editor_property("should_start_on", bool(start_on))


# ---------------------------------------------------------------------------
# Stairs
# ---------------------------------------------------------------------------

STAIR = "SM_Stairs_A"   # 208 wide, climbs 60 cm over 145 cm toward -Y


def flight(P, x, y_start, z, rise, direction, width=208.0, steps_len=145.0, label="Stairs"):
    """A straight flight of SM_Stairs_A chunks starting at (x, y_start, z), climbing 'rise' toward
    direction (-1 = south / -Y, +1 = north / +Y). Adds a hidden collision ramp. Returns the end y."""
    chunks = max(1, int(round(rise / 60.0)))
    zs = rise / (chunks * 60.0)
    yaw = 0.0 if direction < 0 else 180.0
    for i in range(chunks):
        y = y_start + direction * i * steps_len
        P.mesh(STAIR, (x, y, z + i * 60.0 * zs), yaw, (width / 208.0, 1.0, zs), label=label, collision=False)
    run = chunks * steps_len
    # Hidden ramp: a floor tile pitched along the flight, collision only.
    length = math.hypot(run, rise)
    pitch = math.degrees(math.atan2(rise, run))
    ryaw = -90.0 if direction < 0 else 90.0
    P.mesh(FLOOR, (x, y_start, z + 2.0), ryaw, (length / FLOOR_TILE, width / FLOOR_TILE, 1.0), pitch=pitch,
           label="StairRamp", hidden=True, shadow=False)
    return y_start + direction * run


# ---------------------------------------------------------------------------
# Wall dressing
# ---------------------------------------------------------------------------

def attach(P, mesh, axis, fixed, s0, length, z, n, label="Attach", scale_z=1.0, material=None, cull=0.0, remap=None):
    """Galaxy wall attachment (length along +X, back 10 cm into the wall, face toward +Y)
    covering [s0, s0 + length] on a wall line, standing on z."""
    nx, ny = _normal(axis, n)
    d = _dsign(axis, n)
    pivot = s0 if d > 0 else s0 + length
    return P.mesh(mesh, _loc(axis, fixed, pivot, z), kit.yaw_for_normal(nx, ny), (1.0, 1.0, scale_z), label=label,
                  material=material, cull=cull, remap=remap)


def pillar(P, axis, fixed, s0, z, n, mesh="SM_Pillar_B", height=None, label="Pillar", remap=None):
    """Pilaster 50 cm wide standing out of the wall over [s0, s0 + 50] (kit pillars stand behind
    their face, so they are turned round)."""
    nx, ny = _normal(axis, n)
    d = _dsign(axis, n)
    pivot = s0 + 40.0 if d > 0 else s0 + 10.0
    sz = (height / 230.0) if height else 1.0
    return P.mesh(mesh, _loc(axis, fixed, pivot, z), kit.yaw_for_normal(nx, ny) + 180.0, (1.0, 1.0, sz), label=label,
                  remap=remap)


def on_wall(axis, fixed, s, n, out=0.0):
    """World (x, y) of a point on a wall line, pushed 'out' cm into the room; and the yaw facing the room."""
    nx, ny = _normal(axis, n)
    x, y, _z = _loc(axis, fixed, s, 0.0)
    return (x + nx * out, y + ny * out), math.degrees(math.atan2(ny, nx))


def sign(P, material, axis, fixed, s, z, n, size=32.0, label="Sign"):
    """A Galaxy sign decal on a wall face."""
    (x, y), yaw = on_wall(axis, fixed, s, n, 2.0)
    a = P.spawn(unreal.DecalActor, (x, y, z), yaw + 180.0, label)
    if a is None:
        return None
    dc = a.get_editor_property("decal")
    dc.set_editor_property("decal_size", unreal.Vector(8.0, size, size))
    a.set_decal_material(kit.asset(material))
    return a


# ---------------------------------------------------------------------------
# Signs
# ---------------------------------------------------------------------------

def number(P, text, axis, fixed, s, z, n, size=1.5, label="Number"):
    """Cabin number made of SM_Number_x glyphs on a wall face, read from the room side."""
    nx, ny = _normal(axis, n)
    yaw = kit.yaw_for_normal(nx, ny)
    d = _dsign(axis, n)
    step = 16.0 * size
    start = s - d * step * (len(text) - 1) * 0.5
    for i, ch in enumerate(text):
        ss = start + d * i * step
        x, y, zz = _loc(axis, fixed, ss, z)
        P.mesh("SM_Number_%s" % ch, (x + nx * 2.0, y + ny * 2.0, zz), yaw, (size, size, size), label=label,
               collision=False, shadow=False, cull=2500.0)
