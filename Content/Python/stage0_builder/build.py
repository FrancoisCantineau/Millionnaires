"""Builds stage 0 (extended quarters + quarters metro station) in L_TestProcedural1.

Run in the editor (or as a commandlet):
    import stage0_builder.build as b; b.run()

Everything placed is tagged TAG and filed under the Outliner folder Stage0/, so run() first wipes
the previous build. Generated floor / ceiling meshes go to GEN, matte material copies to MATS,
lamp configs to CFG: nothing is written into the asset packs.
"""
import math

import unreal

from quarters_builder import kit, pieces
from . import geom, layout

MAP = "/Game/40-Levels/Testing/L_TestProcedural1"
ORIGIN = (-16790.0, 8870.0, 3100.0)
TAG = "Stage0Builder"
GEN = "/Game/40-Levels/Testing/Stage0/Generated"
MATS = "/Game/10-Arts/Materials/Stage0"
CFG = "/Game/30-Game_Settings/Data/ProceduralMap/Lights/Stage0/"
CFG_SRC = "/Game/30-Game_Settings/Data/ProceduralMap/Lights/"
TRAIN_BP = "/Game/20-Blueprints/ProceduralMap/Train/Tests/TrainTest"
WAGON_BP = "/Game/20-Blueprints/ProceduralMap/Train/Tests/WagonTest"
SIGNAL_BP = "/Game/20-Blueprints/ProceduralMap/Train/BP_TrainSignal"
SATURN = "/Game/Fab/Saturn/saturn"
CUBE = "/Engine/BasicShapes/Cube"

PANEL_H = 300.0
SLAB = 10.0
ROUGH = 0.68

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary

WARM_TYPES = ("cabine", "suite", "salon_vitre", "bar", "refectoire", "observatoire", "infirmerie", "jardin",
              "sanitaires", "cuisine", "coursive", "hall")
ZONES = {"pg": "Zone.Quarter.Station", "p0": "Zone.Quarter.Tech", "p1": "Zone.Quarter.Deck1",
         "p2": "Zone.Quarter.Deck2", "p3": "Zone.Quarter.Deck3"}

for _l in ("Railing", "Rail", "Sleeper", "Stairs", "Frame", "Divider", "TrackBed"):
    kit.BATCH_LABELS.add(_l)


def log(m):
    unreal.log_warning("[stage0] %s" % m)


def W(x, y, z=0.0):
    return (ORIGIN[0] + x, ORIGIN[1] + y, ORIGIN[2] + z)


# ---------------------------------------------------------------------------
# Placement
# ---------------------------------------------------------------------------

class Placer(kit.Placer):
    def __init__(self):
        kit.Placer.__init__(self)
        self._mats = None

    def at(self, folder):
        self.chunk = folder
        self.folder = "Stage0/" + folder
        self.remap = False
        return self

    def finish(self, actor, label):
        actor.tags = [unreal.Name(TAG), unreal.Name("S0_" + self.chunk.replace("/", "_"))]
        actor.set_folder_path(unreal.Name(self.folder))
        key = self.chunk + "/" + label
        n = self.counts.get(key, 0) + 1
        self.counts[key] = n
        actor.set_actor_label("S0_%s_%s_%02d" % (self.chunk.replace("/", "_"), label, n))
        return actor

    def clear(self):
        removed = 0
        for a in self.actors.get_all_level_actors():
            if unreal.Name(TAG) in a.tags:
                self.actors.destroy_actor(a)
                removed += 1
        return removed

    def _materials(self, m, material, remap):
        if self._mats is not None:
            slots = max(1, len(m.static_materials))
            return (list(self._mats) + [self._mats[-1]] * slots)[:slots]
        return kit.Placer._materials(self, m, material, remap)

    def meshm(self, name, loc, yaw, scale, label, mats, **kw):
        self._mats = mats
        try:
            return self.mesh(name, loc, yaw, scale, label=label, **kw)
        finally:
            self._mats = None


# ---------------------------------------------------------------------------
# Materials: matte copies (roughness >= 0.6) of the kit instances
# ---------------------------------------------------------------------------

_matte = {}


def matte(mi):
    if mi is None:
        return None
    name = mi.get_name()
    if "Glass" in name or "Emissive" in name:
        return mi
    if name in _matte:
        return _matte[name]
    path = MATS + "/" + name + "_Matte"
    if eal.does_asset_exist(path):
        m = eal.load_asset(path)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        m = tools.create_asset(name + "_Matte", MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(m, mi)
    try:
        names = [str(n) for n in mel.get_scalar_parameter_names(m)]
    except Exception:
        names = []
    for p in ("Roughness_Primary", "Roughness_Secondary", "Roughness"):
        if p in names:
            mel.set_material_instance_scalar_parameter_value(m, p, ROUGH)
    mel.update_material_instance(m)
    eal.save_loaded_asset(m, False)
    _matte[name] = m
    return m


def style_mats(mesh_name, style):
    """Per-slot matte materials for a kit mesh: 'warm' keeps the kit's light panels, 'metal' its
    metallic variants, 'dark' the dark metal ones."""
    m = kit.asset(mesh_name)
    out = []
    table = {}
    if style in ("metal", "dark"):
        table = dict(kit.REMAP)
    if style == "dark":
        table.update({"MI_Smooth_Surface": "MI_Smooth_Surface_Metal_Dark", "MI_Large_Panel": "MI_Large_Panel_Metal_Dark",
                      "MI_Smooth_Surface_Metal": "MI_Smooth_Surface_Metal_Dark", "MI_Large_Panel_Metal": "MI_Large_Panel_Metal_Dark"})
    for sm in m.static_materials:
        mi = sm.material_interface
        if mi is not None and mi.get_name() in table:
            alt = kit.asset(table[mi.get_name()])
            mi = alt or mi
        out.append(matte(mi))
    return out


def room_style(r):
    if r is None:
        return "metal"
    if r.deck in ("pg", "p0") or r.type in ("technique", "electrique", "voie", "sas", "escalier"):
        return "dark" if (r.cramped or 0) >= 2 or r.type in ("voie", "technique", "electrique") else "metal"
    if r.type in WARM_TYPES:
        return "warm"
    return "metal"


# ---------------------------------------------------------------------------
# Floors and ceilings: exact polygon slabs, generated meshes
# ---------------------------------------------------------------------------

def _gen_mesh(name, slabs):
    """slabs: list of (poly (list of (x, y)), z_bottom, z_top, uv_scale). One static mesh, complex collision."""
    path = GEN + "/" + name
    if not eal.does_asset_exist(path):
        eal.duplicate_asset("/Engine/BasicShapes/Plane", path)
    m = eal.load_asset(path)
    d = m.create_static_mesh_description()
    g = d.create_polygon_group()
    d.set_polygon_group_material_slot_name(g, "Surface")

    def face(pts3, uvs):
        vi = []
        for p, uv in zip(pts3, uvs):
            v = d.create_vertex()
            d.set_vertex_position(v, unreal.Vector(*p))
            i = d.create_vertex_instance(v)
            d.set_vertex_instance_uv(i, unreal.Vector2D(*uv), 0)
            vi.append(i)
        for k in range(1, len(vi) - 1):
            d.create_triangle(g, [vi[0], vi[k], vi[k + 1]])

    for (poly, zb, zt, us) in slabs:
        p = geom.ccw(poly)
        n = len(p)
        # UE front faces wind clockwise seen from the front: top (seen from above) = reversed CCW.
        top = [(x, y, zt) for (x, y) in reversed(p)]
        face(top, [(x / us, y / us) for (x, y, _z) in top])
        bot = [(x, y, zb) for (x, y) in p]
        face(bot, [(x / us, y / us) for (x, y, _z) in bot])
        for i in range(n):
            a, b = p[i], p[(i + 1) % n]
            L = math.hypot(b[0] - a[0], b[1] - a[1]) / us
            h = (zt - zb) / us
            # outward side seen from outside: a -> b is CCW, outside is on the right
            face([(a[0], a[1], zb), (a[0], a[1], zt), (b[0], b[1], zt), (b[0], b[1], zb)], [(0, 0), (0, h), (L, h), (L, 0)])
    m.build_from_static_mesh_descriptions([d], False, False)
    bs = m.get_editor_property("body_setup")
    if bs:
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_loaded_asset(m, False)
    return m


def build_slabs(P, L):
    groups = {}
    R = dict(L.by_id)
    for r in L.extras:
        R[r.id] = r
    for f in L.floors:
        r = R.get(f["room"])
        deck = r.deck if r else "p1"
        kind = f["kind"]
        style = "glass" if kind == "glass_ceiling" else ("floor_" + room_style(r) if kind == "floor" else "ceil_" + room_style(r))
        key = (deck, kind, style)
        for poly in f["polys"]:
            if kind == "floor":
                groups.setdefault(key, []).append((poly, f["z"] - SLAB, f["z"], 300.0))
            elif kind == "glass_ceiling":
                groups.setdefault(key, []).append((poly, f["z"], f["z"] + 4.0, 300.0))
            else:
                groups.setdefault(key, []).append((poly, f["z"], f["z"] + SLAB, 300.0))
    floor_mat = {"warm": matte(kit.asset("MI_Large_Panel_Gray")), "metal": matte(kit.asset("MI_Large_Panel_Metal")),
                 "dark": matte(kit.asset("MI_Large_Panel_Metal_Dark") or kit.asset("MI_Large_Panel_Metal"))}
    ceil_mat = {"warm": matte(kit.asset("MI_Smooth_Surface")), "metal": matte(kit.asset("MI_Smooth_Surface_Metal")),
                "dark": matte(kit.asset("MI_Smooth_Surface_Metal_Dark") or kit.asset("MI_Smooth_Surface_Metal"))}
    glass = kit.asset(pieces.GLASS_MAT)
    P.at("Slabs")
    made = 0
    for (deck, kind, style), slabs in sorted(groups.items()):
        name = "SM_S0_%s_%s" % (deck, style)
        m = _gen_mesh(name, slabs)
        a = P.spawn(unreal.StaticMeshActor, W(0.0, 0.0, 0.0), 0.0, name.replace("SM_S0_", ""))
        c = a.static_mesh_component
        c.set_static_mesh(m)
        if style == "glass":
            mat = glass
            c.set_editor_property("cast_shadow", False)
        elif style.startswith("floor_"):
            mat = floor_mat[style[6:]]
        else:
            mat = ceil_mat[style[5:]]
        c.set_material(0, mat)
        made += 1
    log("slabs: %d meshes, %d polygons" % (made, sum(len(s) for s in groups.values())))


# ---------------------------------------------------------------------------
# Walls
# ---------------------------------------------------------------------------

def seg_strip(P, a, b, n, z0, z1, mesh, base_len, base_h, mats, thick, label, stack=True, max_piece=None, collision=True):
    """Kit pieces covering the segment a -> b (finished face on the segment, facing n, thickness behind)
    from z0 to z1 (local cm)."""
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    H = z1 - z0
    if L < 1.0 or H < 1.0:
        return
    # the kit piece runs along its +X from its pivot; with the face toward n, +X is (ny, -nx)
    ux, uy = n[1], -n[0]
    dirx, diry = (b[0] - a[0]) / L, (b[1] - a[1]) / L
    start = a if (ux * dirx + uy * diry) > 0 else b
    yaw = kit.yaw_for_normal(n[0], n[1])
    count = max(1, int(round(L / (max_piece or base_len))))
    seg = L / count
    nz = max(1, int(math.ceil(H / (base_h * 1.04)))) if stack else 1
    hz = H / nz
    sx = ux if start is a else ux
    for i in range(count):
        px = start[0] + (dirx if start is a else -dirx) * 0.0
        # pivot at the piece start measured along +X
        s = i * seg
        px = start[0] + ux * s
        py = start[1] + uy * s
        for k in range(nz):
            P.meshm(mesh, W(px, py, z0 + k * hz), yaw, (seg / base_len, thick, hz / base_h), label, mats, collision=collision)


def build_walls(P, L):
    R = dict(L.by_id)
    for r in L.extras:
        R[r.id] = r
    stairs_tops = [(s, (s["x"], s["y1"])) for s in L.stairs]
    counts = {}
    for p in L.walls:
        r = R.get(p["room"])
        style = room_style(r)
        k = p["kind"]
        P.at("Walls/" + (r.deck if r else "x"))
        if k == "wall":
            seg_strip(P, p["a"], p["b"], p["n"], p["z0"], p["z1"], pieces.PANEL, 200.0, PANEL_H,
                      style_mats(pieces.PANEL, style), 0.5, "Wall")
        elif k == "glass":
            seg_strip(P, p["a"], p["b"], p["n"], p["z0"], p["z1"], pieces.GLASS_PANEL, 300.0, 230.0,
                      [kit.asset(pieces.GLASS_MAT)], 0.25, "Glass", stack=False, max_piece=300.0)
        elif k == "railing":
            mx, my = (p["a"][0] + p["b"][0]) * 0.5, (p["a"][1] + p["b"][1]) * 0.5
            skip = False
            for (s, (tx, ty)) in stairs_tops:
                if abs(s["z1"] - p["z0"]) < 5.0 and abs(mx - tx) < s["w"] * 0.5 + 40.0 and abs(my - ty) < 160.0:
                    skip = True
            if skip:
                continue
            seg_strip(P, p["a"], p["b"], p["n"], p["z0"], p["z0"] + 110.0, "SM_Platform_Railing_Extension_A", 300.0, 152.0,
                      style_mats("SM_Platform_Railing_Extension_A", "metal"), 1.0, "Railing", stack=False, max_piece=300.0)
        elif k == "frame":
            if p.get("host") and p["room"] != p["host"]:
                continue     # the host room's frame fills the whole thickness
            seg_strip(P, p["a"], p["b"], p["n"], p["z0"], p["z0"] + 300.0, pieces.FRAME_B, 400.0, 300.0,
                      style_mats(pieces.FRAME_B, style), 1.0, "Frame", stack=False, max_piece=400.0)
        counts[k] = counts.get(k, 0) + 1
    # Stairwell divider (full height, between the two flights)
    e = L.by_id["esc"]
    if getattr(e, "divider", None):
        x, ya, yb = e.divider
        P.at("Walls/esc")
        seg_strip(P, (x - 10.0, ya), (x - 10.0, yb), (-1.0, 0.0), e.z0, e.z1, pieces.PANEL, 200.0, PANEL_H,
                  style_mats(pieces.PANEL, "dark"), 0.5, "Divider")
        seg_strip(P, (x + 10.0, yb), (x + 10.0, ya), (1.0, 0.0), e.z0, e.z1, pieces.PANEL, 200.0, PANEL_H,
                  style_mats(pieces.PANEL, "dark"), 0.5, "Divider")
    log("walls: %s" % counts)


# ---------------------------------------------------------------------------
# Doors
# ---------------------------------------------------------------------------

def build_doors(P, L):
    P.at("Doors")
    made = 0
    for d in L.doors:
        # the frame's normal points from the host room into the other: the wall face looks back
        nx, ny = -d["n"][0], -d["n"][1]
        x, y = d["p"]
        yaw = math.degrees(math.atan2(ny, nx))
        a = P.spawn(unreal.ShipDoor, W(x, y, d["z"]), yaw, "Door_" + d["label"])
        if a is None:
            continue
        leaf = a.get_editor_property("leaf")
        leaf.set_static_mesh(kit.asset("SM_Door_B_Static"))
        kit.set_rel(leaf, (-20.0, -200.0, 0.0), 90.0)
        leaf.set_material(0, matte(kit.asset("MI_Large_Panel_Metal")))
        a.set_editor_property("leaf_open_offset", unreal.Vector(0.0, 185.0, 0.0))
        a.set_editor_property("auto_open", True)
        a.set_editor_property("start_locked", bool(d["locked"]))
        a.set_editor_property("only_players", False)
        a.set_editor_property("power_cut_behavior", unreal.ShipDoorPowerCut.FREEZE)
        r = L.by_id.get(d["room"])
        a.set_editor_property("zone_type", kit.tag(ZONES.get(r.deck if r else "p1", "")))
        made += 1
    log("doors: %d" % made)


# ---------------------------------------------------------------------------
# Stairs
# ---------------------------------------------------------------------------

def build_stairs(P, L):
    P.at("Stairs")
    for s in L.stairs:
        rise = s["z1"] - s["z0"]
        run = abs(s["y1"] - s["y0"])
        direction = 1.0 if s["y1"] > s["y0"] else -1.0
        chunks = max(1, int(round(rise / 60.0)))
        zs = rise / (chunks * 60.0)
        step = run / chunks
        ys = step / 145.0
        yaw = 0.0 if direction < 0 else 180.0
        mats = style_mats(pieces.STAIR, "metal")
        for i in range(chunks):
            y = s["y0"] + direction * i * step
            P.meshm(pieces.STAIR, W(s["x"], y, s["z0"] + i * 60.0 * zs), yaw, (s["w"] / 208.0, ys, zs), "Stairs", mats,
                    collision=False)
        length = math.hypot(run, rise)
        pitch = math.degrees(math.atan2(rise, run))
        ryaw = -90.0 if direction < 0 else 90.0
        P.mesh(pieces.FLOOR, W(s["x"], s["y0"], s["z0"] + 2.0), ryaw, (length / 400.0, s["w"] / 400.0, 1.0), pitch=pitch,
               label="StairRamp", hidden=True, shadow=False)
    log("stairs: %d flights" % len(L.stairs))


# ---------------------------------------------------------------------------
# Lamps
# ---------------------------------------------------------------------------

def _cfg(name, source, flicker=None, emergency=None, sound=None):
    path = CFG + name
    asset = eal.load_asset(path) if eal.does_asset_exist(path) else eal.duplicate_asset(CFG_SRC + source, path)
    cfg = asset.get_editor_property("light_config")
    if sound is not None:
        snd = cfg.get_editor_property("sound")
        snd.set_editor_property("sound_enabled", bool(sound))
        cfg.set_editor_property("sound", snd)
    fl = cfg.get_editor_property("flicker")
    em = cfg.get_editor_property("emergency_settings")
    for k, v in (flicker or {}).items():
        fl.set_editor_property(k, v)
    for k, v in (emergency or {}).items():
        em.set_editor_property(k, v)
    cfg.set_editor_property("flicker", fl)
    cfg.set_editor_property("emergency_settings", em)
    asset.set_editor_property("light_config", cfg)
    eal.save_loaded_asset(asset, False)
    return asset


def configs():
    red = unreal.LinearColor(1.0, 0.03, 0.0, 1.0)
    return {
        "steady": _cfg("DA_S0_Steady", "DA_LightFlickering1", flicker={"should_flicker": False},
                       emergency={"is_emergency_light": False, "should_pulse": False}, sound=False),
        "flicker": _cfg("DA_S0_Flicker", "DA_LightFlickering", flicker={"should_flicker": True, "flicker_chance": 0.3,
                        "flicker_duration": 0.12, "flicker_intensity_min": 0.05, "flicker_min_intensity_ratio": 0.0},
                        emergency={"is_emergency_light": False, "should_pulse": False}),
        "emergency": _cfg("DA_S0_Emergency", "DA_LightEmergency", flicker={"should_flicker": False},
                          emergency={"is_emergency_light": True, "emergency_color": red, "emergency_intensity": 4.0,
                                     "should_pulse": True, "pulse_speed": 0.6, "pulse_min_intensity_ratio": 0.35,
                                     "pulse_max_intensity_ratio": 1.0}),
    }


# light type -> (grid spacing cm, intensity cd, temperature K, radius)
LIGHTS = {"interieure": (520.0, 12.0, 3900.0, 800.0), "mixte": (650.0, 9.0, 3600.0, 750.0),
          "spatiale": (900.0, 6.0, 4200.0, 800.0), "lampe": (950.0, 2.5, 2700.0, 520.0)}


def lamp_points(r, spacing):
    x0, y0, x1, y1 = r.bbox
    pts = []
    nx = max(1, int((x1 - x0) // spacing))
    ny = max(1, int((y1 - y0) // spacing))
    for i in range(nx):
        for j in range(ny):
            x = x0 + (i + 0.5) * (x1 - x0) / nx
            y = y0 + (j + 0.5) * (y1 - y0) / ny
            if r.depth(x, y) > 90.0:
                pts.append((x, y))
    if not pts and r.shape in ("ring", "arc"):
        polys = r.polys
        k = max(1, int(round(len(polys) * 220.0 / spacing / 1.0)))
        step = max(1, len(polys) // max(1, int(sum(geom.polygon_area(p) for p in polys) / (spacing * spacing)) or 1))
        for i in range(0, len(polys), step):
            p = polys[i]
            pts.append((sum(q[0] for q in p) / 4.0, sum(q[1] for q in p) / 4.0))
    if not pts:
        c = r.center()
        if r.depth(c[0], c[1]) > 0:
            pts.append(c)
    return pts


def build_lamps(P, L, cfg):
    P.at("Lights")
    made = 0
    rnd = 0
    for r in L.built():
        if r.type in ("ascenseur",) or r.id in ("esc_sal", "jardin"):
            continue
        if r in L.extras and getattr(r, "kind", "") != "connector":
            continue
        lt = r.light if r.light in LIGHTS else "interieure"
        spacing, inten, temp, radius = LIGHTS[lt]
        zone = ZONES.get(r.deck, "")
        if r.type == "escalier":
            zone = "Zone.Quarter.Stairs" if r.id == "esc" else zone
        station = r.deck == "pg"
        pts = lamp_points(r, spacing)
        if r.type == "escalier":
            # one lamp per landing
            pts = []
        for (x, y) in pts:
            rnd += 1
            role = "steady"
            if lt == "lampe" and rnd % 5 == 0:
                role = "flicker"
            elif lt in ("interieure", "mixte") and rnd % 17 == 0:
                role = "flicker"
            z = r.z1 - 2.0
            pieces.spot_lamp(P, W(x, y, z), zone, -1, cfg[role], intensity=inten, radius=radius, temp=temp,
                             outer=60.0 if lt != "lampe" else 50.0, label="Lamp")
            made += 1
            if station or lt == "lampe":
                # minimal emergency lighting: dim red, on its own when the power is cut
                if rnd % 2 == 0 or station:
                    pieces.point_lamp(P, W(x, y, r.z1 - 25.0), zone, -1, cfg["emergency"], intensity=0.01, radius=480.0,
                                      color=(255, 20, 0), label="Emergency", start_on=False)
                    made += 1
    # stairwell: one dim lamp per landing
    e = L.by_id["esc"]
    for dk in layout.DECK_ORDER:
        z = layout.DECK_Z[dk]
        x = (e.bbox[0] + e.bbox[2]) * 0.5
        y = e.bbox[3] - 110.0
        pieces.point_lamp(P, W(x, y, z + 290.0), "Zone.Quarter.Stairs", -1, cfg["steady"], intensity=2.0, radius=450.0,
                          temp=2700.0, label="StairLamp")
        made += 1
    q = L.by_id["esc_q"]
    for z in (layout.DECK_Z["pg"] + 300.0, layout.DECK_Z["p0"] + 280.0):
        pieces.point_lamp(P, W((q.bbox[0] + q.bbox[2]) * 0.5, (q.bbox[1] + q.bbox[3]) * 0.5, z), ZONES["pg"], -1, cfg["flicker"],
                          intensity=1.5, radius=450.0, temp=2600.0, label="StairLamp")
        made += 1
    # Platform edge: emergency strip that turns red in the cut
    quai = L.by_id["quai"]
    for i in range(10):
        x = quai.bbox[0] + 500.0 + i * 1000.0
        pieces.point_lamp(P, W(x, quai.bbox[3] - 60.0, quai.z0 + 40.0), ZONES["pg"], -1, cfg["emergency"], intensity=0.01,
                          radius=600.0, color=(255, 25, 0), label="PlatformEdge", mesh=None, start_on=False)
        made += 1
    log("lamps: %d" % made)


# ---------------------------------------------------------------------------
# Sun, Saturn
# ---------------------------------------------------------------------------

def build_sky(P):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    sun = None
    for a in sub.get_all_level_actors():
        if isinstance(a, unreal.DirectionalLight) and unreal.Name(TAG) not in a.tags:
            sun = a
    if sun is not None:
        # Low sun from the north-west through the glazing; ~8x the interior lighting level of this map.
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-17.5, yaw=64.8), False)
        lc = sun.get_component_by_class(unreal.DirectionalLightComponent)
        lc.set_editor_property("intensity", 8.0)
        lc.set_editor_property("light_source_angle", 0.06)     # the Sun seen from Saturn: hard shadows
        lc.set_editor_property("cast_shadows", True)
        lc.set_editor_property("temperature", 5800.0)
        lc.set_editor_property("use_temperature", True)
        log("sun set: pitch -17.5 yaw 64.8, 8 lux, angle 0.06")
    P.at("Sky")
    # Faint warm reflection of Saturn, from the planet's side
    fill = P.spawn(unreal.DirectionalLight, W(0.0, 0.0, 3000.0), 0.0, "SaturnShine", pitch=-8.0)
    if fill:
        fill.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-8.0, yaw=105.0), False)
        lc = fill.get_component_by_class(unreal.DirectionalLightComponent)
        lc.set_editor_property("intensity", 0.25)
        lc.set_editor_property("light_color", unreal.Color(r=255, g=214, b=160, a=255))
        lc.set_editor_property("cast_shadows", False)
        lc.set_editor_property("atmosphere_sun_light", False)
        lc.set_editor_property("forward_shading_priority", 0)
        try:
            lc.set_editor_property("atmosphere_sun_light_index", 1)
        except Exception:
            pass
    have = False
    for a in sub.get_all_level_actors():
        if isinstance(a, unreal.StaticMeshActor) and a.static_mesh_component.static_mesh and "saturn" in a.static_mesh_component.static_mesh.get_name().lower():
            have = True
    if not have and eal.does_asset_exist(SATURN):
        m = eal.load_asset(SATURN)
        s = P.spawn(unreal.StaticMeshActor, W(-30000.0, -420000.0, 40000.0), 20.0, "Saturn")
        s.static_mesh_component.set_static_mesh(m)
        bb = m.get_bounding_box()
        size = max(bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z) or 1.0
        sc = 260000.0 / size
        s.set_actor_scale3d(unreal.Vector(sc, sc, sc))
        s.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        s.static_mesh_component.set_editor_property("cast_shadow", False)
        log("saturn placed, mesh size %.0f -> scale %.1f" % (size, sc))


# ---------------------------------------------------------------------------
# Station: track, metro line, train, signal, power panel
# ---------------------------------------------------------------------------

def _add_component(actor, cls):
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    root = sds.k2_gather_subobject_data_for_instance(actor)[0]
    params = unreal.AddNewSubobjectParams(parent_handle=root, new_class=cls, blueprint_context=None)
    handle, fail = sds.add_new_subobject(params)
    if not fail.is_empty():
        log("component %s failed: %s" % (cls, fail))
        return None
    return unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle))


def build_station(P, L):
    P.at("Station")
    v = L.by_id["voie"]
    quai = L.by_id["quai"]
    yc = (v.bbox[1] + v.bbox[3]) * 0.5
    zr = v.z0
    cube = eal.load_asset(CUBE)
    rail_mat = matte(kit.asset("MI_Smooth_Surface_Metal_Dark") or kit.asset("MI_Smooth_Surface_Metal"))
    sleeper_mat = matte(kit.asset("MI_Large_Panel_Metal_Dark") or kit.asset("MI_Large_Panel_Metal"))
    x0, x1 = v.bbox[0] + 100.0, v.bbox[2] - 100.0
    # Ballast-free slab track: sleepers every 70 cm, two rails 143.5 cm apart.
    n = int((x1 - x0) // 70.0)
    for i in range(n):
        x = x0 + i * 70.0
        P.meshm(CUBE, W(x + 35.0, yc, zr + 8.0), 0.0, (0.24, 2.6, 0.16), "Sleeper", [sleeper_mat], shadow=False)
    for dy in (-71.75, 71.75):
        seg = 2000.0
        x = x0
        while x < x1 - 1.0:
            ln = min(seg, x1 - x)
            P.meshm(CUBE, W(x + ln * 0.5, yc + dy, zr + 16.0 + 8.0), 0.0, (ln / 100.0, 0.07, 0.16), "Rail", [rail_mat])
            x += ln
    rail_top = zr + 32.0
    # Metro line: spline along the track, line component tagged Zone.Metro.Line1
    line = P.spawn(unreal.Actor, W(x0, yc, rail_top), 0.0, "MetroLine1")
    sp = _add_component(line, unreal.SplineComponent)
    mlc = _add_component(line, unreal.MetroLineComponent)
    if mlc:
        mlc.set_editor_property("zone_type", kit.tag("Zone.Metro.Line1"))
    if sp:
        pts = [unreal.Vector(*W(x0 + (x1 - x0) * t, yc, rail_top)) for t in (0.0, 0.25, 0.5, 0.75, 1.0)]
        sp.set_spline_points(pts, unreal.SplineCoordinateSpace.WORLD, True)
        for i in range(len(pts)):
            sp.set_spline_point_type(i, unreal.SplinePointType.LINEAR, True)
    # Station: middle-east of the platform, attached to the line (auto-discovered by the trains)
    sx = quai.bbox[0] + (quai.bbox[2] - quai.bbox[0]) * 0.62
    st = P.spawn(unreal.MetroStation, W(sx, yc, rail_top), 0.0, "Station_Quartiers")
    st.attach_to_actor(line, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD,
                       unreal.AttachmentRule.KEEP_WORLD, False)
    st.set_editor_property("dwell_time", 12.0)
    dist = sx - x0
    # Train: head (spline follower, its test cube hidden) and dressed wagons behind it
    head_cls = eal.load_blueprint_class(TRAIN_BP)
    wagon_cls = eal.load_blueprint_class(WAGON_BP)
    head = P.spawn(head_cls, W(sx - 3.0, yc, rail_top), 0.0, "Train_Head")
    wagons = []
    wlen = 1800.0
    probe = P.spawn(wagon_cls, W(sx - 2000.0, yc, rail_top), 0.0, "Train_Wagon")
    if probe:
        o, e = probe.get_actor_bounds(True)
        if e.x > 100.0:
            wlen = e.x * 2.0 + 60.0
        wagons.append(probe)
    for i in range(1, 4):
        w = P.spawn(wagon_cls, W(sx - 3.0 - wlen * (i + 0.5), yc, rail_top), 0.0, "Train_Wagon")
        if w:
            wagons.append(w)
    if probe:
        probe.set_actor_location(unreal.Vector(*W(sx - 3.0 - wlen * 0.5, yc, rail_top)), False, False)
    for w in wagons:
        w.set_editor_property("desired_distance_behind", wlen)
    if head:
        for c in head.get_components_by_class(unreal.StaticMeshComponent):
            c.set_visibility(False)
            c.set_hidden_in_game(True)
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        f = head.get_component_by_class(unreal.SplineFollowerComponent)
        if f:
            f.set_editor_property("spline_owner", line)
            f.set_editor_property("initial_distance_along_spline", max(0.0, dist - 3.0))
            f.set_editor_property("wagons", wagons)
            f.set_editor_property("stations", [st])
            f.set_editor_property("cruise_speed", 1400.0)
            f.set_editor_property("brake_distance", 2500.0)
        else:
            log("train head has no SplineFollowerComponent")
    log("train: wagon length %.0f, %d wagons, station at %.0f cm along the line" % (wlen, len(wagons), dist))
    # Departures board in the hall, facing the stairs from the platform
    sig_cls = eal.load_blueprint_class(SIGNAL_BP)
    hg = L.by_id["hall_g"]
    if sig_cls:
        sig = P.spawn(sig_cls, W((hg.bbox[0] + hg.bbox[2]) * 0.5, hg.bbox[3] - 40.0, hg.z0 + 300.0), -90.0, "DepartureBoard")
        if sig:
            try:
                sig.set_editor_property("Station", st)
            except Exception as ex:
                log("signal station var: %s" % ex)
    # Power panel in the control post: cuts the station and the line at start, repaired by interaction
    po = L.by_id["poste"]
    pp = P.spawn(unreal.ShipPowerPanel, W((po.bbox[0] + po.bbox[2]) * 0.5, po.bbox[1] + 20.0 + 25.0, po.z0), 90.0, "PowerPanel")
    if pp:
        pm = pp.get_editor_property("panel_mesh")
        pm.set_static_mesh(kit.asset("SM_Console_A"))
        zones = unreal.GameplayTagContainer()
        if not zones.import_text('(GameplayTags=((TagName="Zone.Quarter.Station"),(TagName="Zone.Metro")))'):
            log("tag container import failed")
        pp.set_editor_property("zones", zones)
        pp.set_editor_property("cut_power_on_begin_play", True)
    # Crowbar spot (q4): a marker for the item system
    for m in L.marks:
        if m.get("id") == "q4":
            t = P.spawn(unreal.TargetPoint, W(layout._f(m["x"]), layout._f(m["y"]), layout.DECK_Z[m["deck"]] + 20.0), 0.0, "Crowbar")
            if t:
                t.tags = list(t.tags) + [unreal.Name("Stage0_Crowbar")]
    return st


# ---------------------------------------------------------------------------
# Player start
# ---------------------------------------------------------------------------

def move_player_start(L):
    r = L.by_id["c_o3"]
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    c = r.center()
    for a in sub.get_all_level_actors():
        if isinstance(a, unreal.PlayerStart):
            a.set_actor_location(unreal.Vector(*W(c[0], c[1], r.z0 + 100.0)), False, False)
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0), False)
            log("player start -> %s" % a.get_actor_location())
            return a


# ---------------------------------------------------------------------------

def run(save=True, sections=None):
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name().split(".")[0] != MAP:
        unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    # World Partition: spatially loaded actors are not loaded with the map, load them all (else the
    # previous build could not be wiped).
    wpl = unreal.WorldPartitionBlueprintLibrary
    descs = wpl.get_actor_descs()
    if descs:
        wpl.load_actors([d.guid for d in descs])
        log("world partition: %d actor descs loaded" % len(descs))
    L = layout.build_layout()
    log(L.report().split("\n")[0])
    P = Placer()
    log("cleared %d actors" % P.clear())
    todo = sections or ("slabs", "walls", "doors", "stairs", "lamps", "sky", "station", "start")
    if "slabs" in todo:
        build_slabs(P, L)
    if "walls" in todo:
        build_walls(P, L)
    if "doors" in todo:
        build_doors(P, L)
    if "stairs" in todo:
        build_stairs(P, L)
    if "lamps" in todo:
        build_lamps(P, L, configs())
    P.flush()
    if "sky" in todo:
        build_sky(P)
    if "station" in todo:
        build_station(P, L)
        P.flush()
    if "start" in todo:
        move_player_start(L)
    log("placed %d labelled actors, %d instances" % (P.total(), P.instances))
    if save:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
        log("saved")
    return L
