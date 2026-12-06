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
ROUGH = 0.8
METAL = 0.15
ROUGH_GAIN = 2.6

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
        # Always loaded: the train runs ~250 m from the player and the zone is one piece.
        try:
            actor.set_editor_property("is_spatially_loaded", False)
        except Exception:
            pass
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
_matte_logged = set()


# Copies of pack masters with bUsedWithInstancedStaticMeshes set (the packs' own masters lack it and are
# not ours to re-save): our matte instances hang off these, with the pack chain's values flattened in.
ISM_MASTERS = {"MAT_Trims_Master": "/Game/10-Arts/Materials/Masters/MAT_Trims_Master_ISM",
               "MM_base_master": "/Game/10-Arts/Materials/Masters/MM_base_master_ISM"}


def _to_ism_master(m):
    base = m.get_base_material()
    path = ISM_MASTERS.get(base.get_name()) if base else None
    if not path or not eal.does_asset_exist(path):
        return
    new = eal.load_asset(path)
    sc = {n: mel.get_material_instance_scalar_parameter_value(m, n) for n in mel.get_scalar_parameter_names(base)}
    ve = {n: mel.get_material_instance_vector_parameter_value(m, n) for n in mel.get_vector_parameter_names(base)}
    tx = {n: mel.get_material_instance_texture_parameter_value(m, n) for n in mel.get_texture_parameter_names(base)}
    sw = {}
    for n in mel.get_static_switch_parameter_names(base):
        try:
            sw[n] = mel.get_material_instance_static_switch_parameter_value(m, n)
        except Exception:
            pass
    mel.set_material_instance_parent(m, new)
    for n, v in sc.items():
        mel.set_material_instance_scalar_parameter_value(m, n, v)
    for n, v in ve.items():
        mel.set_material_instance_vector_parameter_value(m, n, v)
    for n, v in tx.items():
        if v is not None:
            mel.set_material_instance_texture_parameter_value(m, n, v)
    for n, v in sw.items():
        mel.set_material_instance_static_switch_parameter_value(m, n, v)
    mel.update_material_instance(m)


def matte(mi, folder=MATS):
    if mi is None:
        return None
    name = mi.get_name()
    if "Glass" in name or "Emissive" in name or "LightBox" in name or "LED" in name:
        return mi
    if name in _matte:
        return _matte[name]
    path = folder + "/" + name + "_Matte"
    if eal.does_asset_exist(path):
        m = eal.load_asset(path)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        m = tools.create_asset(name + "_Matte", folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(m, mi)
        _to_ism_master(m)
    try:
        names = [str(n) for n in mel.get_scalar_parameter_names(m)]
    except Exception:
        names = []
    set_ = []
    for p in names:
        lp = p.lower()
        if "clear coat" in lp or "clearcoat" in lp:
            v = 0.0 if "rough" not in lp else ROUGH
            mel.set_material_instance_scalar_parameter_value(m, p, v)
            set_.append("%s=%.2f" % (p, v))
        elif "rough" in lp and "contrast" not in lp:
            # In both pack masters (Trims: SRM.g x Roughness_Primary/Secondary, MM_base: RMA x 'roughness
            # value') the parameter multiplies the texture's roughness (~0.3): a gain of 2.6 lands the
            # surfaces around 0.75-0.85.
            v = ROUGH_GAIN
            mel.set_material_instance_scalar_parameter_value(m, p, v)
            set_.append("%s=%.2f" % (p, v))
        elif "metal" in lp and "contrast" not in lp:
            # painted / brushed panels, not mirrors: metal at most 0.2
            mel.set_material_instance_scalar_parameter_value(m, p, METAL)
            set_.append("%s=%.2f" % (p, METAL))
        elif "reflection" in lp:
            # Trims master: a fake cube-map reflection added to the emissive; off
            mel.set_material_instance_scalar_parameter_value(m, p, 0.0)
            set_.append("%s=0.00" % p)
    if name not in _matte_logged:
        _matte_logged.add(name)
        log("matte %s: %s" % (name, ", ".join(set_) or "no roughness parameter (%s)" % ", ".join(names[:12])))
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
        # Safety night lights: off while the power is on, steady amber when it is cut (~8 % of a room's
        # normal level); 'night_dim' for the cramped technical spaces (flashlight territory, never black).
        "night": _cfg("DA_S0_NightLight", "DA_LightEmergency", flicker={"should_flicker": False},
                      emergency={"is_emergency_light": True, "emergency_color": NIGHT_COLOR, "emergency_intensity": NIGHT_CD,
                                 "should_pulse": False}),
        "night_dim": _cfg("DA_S0_NightLightDim", "DA_LightEmergency", flicker={"should_flicker": False},
                          emergency={"is_emergency_light": True, "emergency_color": NIGHT_COLOR, "emergency_intensity": NIGHT_CD * 0.5,
                                     "should_pulse": False}),
        "exit": _cfg("DA_S0_ExitSign", "DA_LightEmergency", flicker={"should_flicker": False},
                     emergency={"is_emergency_light": True, "emergency_color": unreal.LinearColor(1.0, 0.72, 0.35, 1.0),
                                "emergency_intensity": NIGHT_CD * 0.8, "should_pulse": False}),
    }


NIGHT_COLOR = unreal.LinearColor(1.0, 0.45, 0.08, 1.0)   # amber
NIGHT_CD = 6.0


# light type -> (grid spacing cm, intensity cd, temperature K, radius)
LIGHTS = {"interieure": (520.0, 55.0, 3900.0, 950.0), "mixte": (650.0, 55.0, 3600.0, 900.0),
          "spatiale": (900.0, 28.0, 4200.0, 950.0), "lampe": (950.0, 13.0, 2700.0, 650.0)}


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


def _near_wall(r, x, y, inset=35.0):
    """Closest point to (x, y) that is still 'inset' cm inside the room: where a wall strip goes."""
    best = None
    for k in range(16):
        a = k * math.pi / 8.0
        dx, dy = math.cos(a), math.sin(a)
        d = 0.0
        while d < 2500.0:
            d += 20.0
            if r.depth(x + dx * d, y + dy * d) < inset:
                d -= 20.0
                break
        if best is None or d < best[0]:
            best = (d, x + dx * d, y + dy * d)
    return (best[1], best[2]) if best else (x, y)


def build_lamps(P, L, cfg):
    P.at("Lights")
    made = 0
    rnd = 0
    for r in L.built():
        if r.type in ("ascenseur",) or r.id in ("esc_sal",):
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
            if r.id == "jardin":
                # glass roof: no hanging lamps, low warm garden lights among the beds instead
                pieces.point_lamp(P, W(x, y, r.z0 + 110.0), zone, -1, cfg["steady"], intensity=inten * 1.2, radius=radius,
                                  temp=3200.0, label="GardenLamp", mesh=None)
            else:
                pieces.spot_lamp(P, W(x, y, z), zone, -1, cfg[role], intensity=inten, radius=radius, temp=temp,
                                 outer=60.0 if lt != "lampe" else 50.0, label="Lamp")
            made += 1
            # Safety night light: a low amber strip on the nearest wall, lit only during a power cut
            # (dimmer in the cramped spaces: the flashlight is needed there, but it is never pitch black).
            wx, wy = _near_wall(r, x, y)
            role = "night_dim" if (r.cramped or 0) >= 2 or lt == "lampe" else "night"
            pieces.point_lamp(P, W(wx, wy, r.z0 + 30.0), zone, -1, cfg[role], intensity=0.01, radius=650.0,
                              color=(255, 115, 20), label="NightLight", mesh=None, start_on=False)
            made += 1
            if station and rnd % 2 == 0:
                # the station keeps its red pulsing alarm lamps as well
                pieces.point_lamp(P, W(x, y, r.z1 - 25.0), zone, -1, cfg["emergency"], intensity=0.01, radius=480.0,
                                  color=(255, 20, 0), label="Emergency", start_on=False)
                made += 1
    # stairwell: one dim lamp per landing
    e = L.by_id["esc"]
    for dk in layout.DECK_ORDER:
        z = layout.DECK_Z[dk]
        x = (e.bbox[0] + e.bbox[2]) * 0.5
        y = e.bbox[3] - 110.0
        pieces.point_lamp(P, W(x, y, z + 290.0), "Zone.Quarter.Stairs", -1, cfg["steady"], intensity=6.0, radius=500.0,
                          temp=2700.0, label="StairLamp")
        # exit sign over the landing door: warm white, lit on the backup supply during a cut
        pieces.point_lamp(P, W(x, y, z + 235.0), "Zone.Quarter.Stairs", -1, cfg["exit"], intensity=0.01, radius=550.0,
                          color=(255, 190, 120), label="ExitSign", mesh=None, start_on=False)
        made += 2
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

SUN_LUX = 25.0
SUN_PITCH, SUN_YAW = -14.0, 28.0


def build_sky(P):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    sun = None
    for a in sub.get_all_level_actors():
        if isinstance(a, unreal.DirectionalLight) and unreal.Name(TAG) not in a.tags:
            sun = a
    if sun is not None:
        # Low sun from the north-west, grazing through the north bays. Saturn lies north (-y) of the
        # station: with the light travelling toward yaw 64.8 the planet showed only its night side to the
        # station (black in every bay). At yaw 28 the sun is off to the side: a lit crescent on its west
        # limb, lit rings, and the light still rakes the bays.
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=SUN_PITCH, yaw=SUN_YAW), False)
        lc = sun.get_component_by_class(unreal.DirectionalLightComponent)
        # Saturn gets ~1/90 of the Earth's sunlight: about 6x a well lit interior. In this map's exposure the
        # interiors sit around 5-8 lux, hence 40.
        lc.set_editor_property("intensity", SUN_LUX)
        lc.set_editor_property("light_source_angle", 0.06)     # the Sun seen from Saturn: hard shadows
        lc.set_editor_property("cast_shadows", True)
        lc.set_editor_property("temperature", 5800.0)
        lc.set_editor_property("use_temperature", True)
        log("sun set: pitch %.1f yaw %.1f, %.0f lux, angle 0.06" % (SUN_PITCH, SUN_YAW, SUN_LUX))
    P.at("Sky")
    # Faint warm reflection of Saturn, from the planet's side
    fill = P.spawn(unreal.DirectionalLight, W(0.0, 0.0, 3000.0), 0.0, "SaturnShine", pitch=-8.0)
    if fill:
        fill.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-8.0, yaw=105.0), False)
        lc = fill.get_component_by_class(unreal.DirectionalLightComponent)
        lc.set_editor_property("intensity", SUN_LUX * 0.02)    # planet-shine: a faint warm fill from Saturn's side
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
            # The planet's simple collision (BlockAll, 70 km wide box with the rings) encloses the
            # whole station: the PlayerStart was rejected and the pawn pushed out onto its surface.
            smc = a.static_mesh_component
            # 30 km away: World Partition never streams its cell in around the station, so in game the
            # planet was missing from the bays. Always loaded.
            if a.get_editor_property("is_spatially_loaded"):
                a.modify()
                a.set_editor_property("is_spatially_loaded", False)
                log("saturn %s: no longer spatially loaded" % a.get_actor_label())
            if smc.get_collision_enabled() != unreal.CollisionEnabled.NO_COLLISION:
                a.modify()
                smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                smc.set_collision_profile_name("NoCollision")
                log("saturn %s: collision turned off" % a.get_actor_label())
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


STATION_MATS = "/Game/10-Arts/Materials/Station"
TM = "/Game/TheMetro/Meshes/"

LOOP_R = 4000.0              # radius of the loop's two half-turns
LOOP_EXT = 4000.0            # straight tunnel beyond each end of the station's track room
TECH_X0, TECH_X1 = -5500.0, -2500.0   # "Technique" service platform along the return leg
TECH_W = 900.0               # its depth from the track axis (walkway: 280..500)
WAGON_FLOOR = 90.0           # WagonTest: floor 90 cm below the actor pivot
WAGON_HALF_W = 165.0         # WagonTest: half width of the body

for _l in ("ScreenDoor", "Tunnel"):
    kit.BATCH_LABELS.add(_l)


def tm_mats(mesh):
    """Matte copies (in our tree) of a TheMetro mesh's materials, slot by slot."""
    m = kit.asset(TM + mesh)
    if m is None:
        return None
    return [matte(sm.material_interface, STATION_MATS) for sm in m.static_materials]


def loop_path(L):
    """Closed polyline of the line's track axis (local cm), driven in the +x direction along the station.

    Returns (points, info): info has yc (track axis y at the station), yr (return leg y), xw, xe."""
    v = L.by_id["voie"]
    yc = (v.bbox[1] + v.bbox[3]) * 0.5
    vx0, vx1 = v.bbox[0], v.bbox[2]
    xw, xe = vx0 - LOOP_EXT, vx1 + LOOP_EXT
    yr = yc + 2.0 * LOOP_R
    pts = []
    xs = sorted(set([xw, vx0, vx1] + [x for x in range(int(xw), int(xe), 1000)]))
    pts += [(float(x), yc) for x in xs if x < xe - 1.0]
    for k in range(37):                       # east half-turn, turning left (towards +y)
        a = math.radians(-90.0 + 180.0 * k / 36.0)
        pts.append((xe + LOOP_R * math.cos(a), yc + LOOP_R + LOOP_R * math.sin(a)))
    xs = sorted(set([TECH_X0, TECH_X1] + [x for x in range(int(xw), int(xe), 1000)]), reverse=True)
    pts += [(float(x), yr) for x in xs if xw + 1.0 < x < xe - 1.0]
    for k in range(36):                       # west half-turn
        a = math.radians(90.0 + 180.0 * k / 36.0)
        pts.append((xw + LOOP_R * math.cos(a), yc + LOOP_R + LOOP_R * math.sin(a)))
    return pts, {"yc": yc, "yr": yr, "xw": xw, "xe": xe, "vx0": vx0, "vx1": vx1}


def _left(d):
    return (-d[1], d[0])


def _vertex_normals(pts):
    n = len(pts)
    out = []
    for i in range(n):
        p0, p1, p2 = pts[i - 1], pts[i], pts[(i + 1) % n]
        d0 = _unit(p1[0] - p0[0], p1[1] - p0[1])
        d1 = _unit(p2[0] - p1[0], p2[1] - p1[1])
        l0, l1 = _left(d0), _left(d1)
        m = _unit(l0[0] + l1[0], l0[1] + l1[1])
        k = 1.0 / max(0.5, m[0] * l1[0] + m[1] * l1[1])
        out.append((m[0] * k, m[1] * k))
    return out


def _unit(x, y):
    d = math.hypot(x, y) or 1.0
    return (x / d, y / d)


def build_tunnel(P, L, pts, info):
    """The loop's tunnel outside the station: track bed, walkway, walls, ceiling (generated meshes)."""
    v = L.by_id["voie"]
    s = L.by_id["secours"]
    zr, zc, zw = v.z0, v.z1, s.z0
    N = _vertex_normals(pts)
    n = len(pts)
    yc, yr = info["yc"], info["yr"]
    groups = {"wall": [], "floor": [], "walk": [], "ceil": []}

    def off(i, o):
        return (pts[i][0] + N[i][0] * o, pts[i][1] + N[i][1] * o)

    def quad(i, j, o0, o1):
        return [off(i, o0), off(j, o0), off(j, o1), off(i, o1)]

    tunnel_len = 0.0
    for i in range(n):
        j = (i + 1) % n
        a, b = pts[i], pts[j]
        in_station = abs(a[1] - yc) < 1.0 and abs(b[1] - yc) < 1.0 and min(a[0], b[0]) >= info["vx0"] - 1.0 and max(a[0], b[0]) <= info["vx1"] + 1.0
        if in_station:
            continue
        tunnel_len += math.hypot(b[0] - a[0], b[1] - a[1])
        plat = abs(a[1] - yr) < 1.0 and abs(b[1] - yr) < 1.0 and min(a[0], b[0]) >= TECH_X0 - 1.0 and max(a[0], b[0]) <= TECH_X1 + 1.0
        wl = TECH_W if plat else 500.0
        groups["wall"].append((quad(i, j, -300.0, -280.0), zr - SLAB, zc, 300.0))
        groups["wall"].append((quad(i, j, wl - 20.0, wl), zr - SLAB, zc, 300.0))
        groups["floor"].append((quad(i, j, -300.0, 280.0), zr - SLAB, zr, 300.0))
        groups["walk"].append((quad(i, j, 280.0, wl), zr - SLAB, zw, 300.0))
        groups["ceil"].append((quad(i, j, -300.0, wl), zc, zc + SLAB, 300.0))
    # Service platform end walls (between the walkway wall line and the platform's back wall)
    for x0 in (TECH_X0, TECH_X1 - 20.0):
        groups["wall"].append((geom.rect_pts(x0, yr - TECH_W, x0 + 20.0, yr - 480.0), zr - SLAB, zc, 300.0))
    mats = {"wall": matte(kit.asset("MI_Large_Panel_Metal_Dark") or kit.asset("MI_Large_Panel_Metal")),
            "floor": matte(kit.asset("MI_Large_Panel_Metal_Dark") or kit.asset("MI_Large_Panel_Metal")),
            "walk": matte(kit.asset("MI_Large_Panel_Metal")),
            "ceil": matte(kit.asset("MI_Smooth_Surface_Metal_Dark") or kit.asset("MI_Smooth_Surface_Metal"))}
    P.at("Station/Tunnel")
    for k, slabs in groups.items():
        name = "SM_S0_tunnel_" + k
        m = _gen_mesh(name, slabs)
        a = P.spawn(unreal.StaticMeshActor, W(0.0, 0.0, 0.0), 0.0, "Tunnel_" + k)
        a.static_mesh_component.set_static_mesh(m)
        a.static_mesh_component.set_material(0, mats[k])
    log("tunnel: %.0f m outside the station, %d prisms" % (tunnel_len / 100.0, sum(len(g) for g in groups.values())))
    return tunnel_len


def build_track(P, L, pts):
    """Sleepers every 70 cm and two rails all around the loop."""
    v = L.by_id["voie"]
    zr = v.z0
    rail_mat = matte(kit.asset("MI_Smooth_Surface_Metal_Dark") or kit.asset("MI_Smooth_Surface_Metal"))
    sleeper_mat = matte(kit.asset("MI_Large_Panel_Metal_Dark") or kit.asset("MI_Large_Panel_Metal"))
    P.at("Station/Track")
    n = len(pts)
    carry = 0.0
    sleepers = 0
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        dx, dy = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(dx, dy)
        if ln < 1.0:
            continue
        ux, uy = dx / ln, dy / ln
        lx, ly = -uy, ux
        yaw = math.degrees(math.atan2(dy, dx))
        mx, my = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5
        for g in (-71.75, 71.75):
            P.meshm(CUBE, W(mx + lx * g, my + ly * g, zr + 24.0), yaw, ((ln + 4.0) / 100.0, 0.07, 0.16), "Rail", [rail_mat])
        s = carry
        while s < ln:
            P.meshm(CUBE, W(a[0] + ux * s, a[1] + uy * s, zr + 8.0), yaw, (0.24, 2.6, 0.16), "Sleeper", [sleeper_mat], shadow=False)
            sleepers += 1
            s += 70.0
        carry = s - ln
    log("track: %d sleepers" % sleepers)


def build_screen_doors(P, L):
    """Platform screen doors (TheMetro kit) along the platform edge: 6 m modules, 4 m glazed frame + 2 m doors.
    A gap is left at the level crossing at the end of the platform."""
    q = L.by_id["quai"]
    z = q.z0
    cross = getattr(L, "crossing", None)
    x_end = (cross["x"] - cross["w"] * 0.5 - 150.0) if cross else q.bbox[2] - 20.0
    # Platform nose: the edge overhangs the track bed up to 15 cm from the train's side.
    v = L.by_id["voie"]
    yc = (v.bbox[1] + v.bbox[3]) * 0.5
    edge = yc - WAGON_HALF_W - 15.0
    nose = [(q.bbox[0] + 20.0, q.bbox[3] - 1.0), (x_end, q.bbox[3] - 1.0), (x_end, edge), (q.bbox[0] + 20.0, edge)]
    m = _gen_mesh("SM_S0_pg_platform_nose", [(nose, z - 25.0, z, 300.0)])
    P.at("Station/ScreenDoors")
    a = P.spawn(unreal.StaticMeshActor, W(0.0, 0.0, 0.0), 0.0, "PlatformNose")
    a.static_mesh_component.set_static_mesh(m)
    a.static_mesh_component.set_material(0, matte(kit.asset("MI_Large_Panel_Metal")))
    mats = {k: tm_mats(k) for k in ("SM_Doors_4m", "SM_Doors_1m", "SM_DoorsTop_2m", "SM_Footplate_2m", "SM_Footplate_4m")}
    glass2, glass1 = tm_mats("SM_Glass_2m"), tm_mats("SM_Glass_1m")
    if mats["SM_Doors_4m"] is None:
        log("TheMetro meshes missing: no screen doors")
        return
    P.at("Station/ScreenDoors")
    F = q.bbox[0] + 20.0 + 400.0
    modules = 0
    while F + 200.0 <= x_end:
        put = lambda mesh, dx, dy, dz, mm, sc=(1.0, 1.0, 1.0): P.meshm(TM + mesh, W(F + dx, edge + dy, z + dz), -90.0, sc, "ScreenDoor", mm)
        put("SM_Doors_4m", 0.0, -30.0, 7.0, mats["SM_Doors_4m"])
        put("SM_Glass_2m", -205.0, -28.0, 17.0, glass2)
        put("SM_Glass_2m", -10.0, -28.0, 17.0, glass2)
        put("SM_Doors_1m", 99.0, -19.0, 7.0, mats["SM_Doors_1m"])
        put("SM_Doors_1m", 210.0, -19.0, 7.0, mats["SM_Doors_1m"])
        put("SM_Glass_1m", 90.0, -18.0, 17.0, glass1, (1.0, 0.94, 1.0))
        put("SM_Glass_1m", 200.0, -18.0, 17.0, glass1, (1.0, 0.94, 1.0))
        put("SM_DoorsTop_2m", 200.0, -10.0, 227.0, mats["SM_DoorsTop_2m"])
        put("SM_Footplate_4m", 0.0, 0.0, 2.0, mats["SM_Footplate_4m"])
        put("SM_Footplate_2m", 200.0, 0.0, 2.0, mats["SM_Footplate_2m"])
        F += 600.0
        modules += 1
    # Service gate at the crossing: two barrier posts
    if cross:
        pm = tm_mats("SM_PoleBarrier_01a")
        for x in (cross["x"] - cross["w"] * 0.5 - 60.0, cross["x"] + cross["w"] * 0.5 + 60.0):
            P.meshm(TM + "SM_PoleBarrier_01a", W(x, edge - 40.0, z), 0.0, (1.0, 1.0, 1.0), "Barrier", pm)
    # Advertising light boxes on the back wall, facing the track
    lb = tm_mats("SM_LightBox_02a")
    for i in range(4):
        x = q.bbox[0] + 1200.0 + i * 2400.0 + 300.0
        P.meshm(TM + "SM_LightBox_02a", W(x, q.bbox[1] + 20.0 + 9.0, z + 60.0), -90.0, (1.0, 1.0, 1.0), "LightBox", lb)
    log("screen doors: %d modules up to x=%.0f" % (modules, F - 400.0))


def build_crossing(P, L):
    """Steps down from the platform into the track bed and up onto the walkway, at the end of the platform."""
    c = getattr(L, "crossing", None)
    if not c:
        return
    v = L.by_id["voie"]
    q = L.by_id["quai"]
    s = L.by_id["secours"]
    zr = v.z0
    mats = style_mats(pieces.PANEL, "dark")[:1]
    P.at("Station/Crossing")
    rise = (q.z0 - zr) / 3.0
    y_q, y_s = v.bbox[1] + 20.0, v.bbox[3] - 20.0
    for k in (1, 2):
        top = q.z0 - rise * k
        h = top - (zr - SLAB)
        # platform side: steps going down towards the track (y increasing)
        y0 = y_q + (k - 1) * 50.0
        P.meshm(CUBE, W(c["x"], y0 + 25.0, zr - SLAB + h * 0.5), 0.0, (c["w"] / 100.0, 0.5, h / 100.0), "Step", mats)
        # walkway side: mirror
        y1 = y_s - k * 50.0
        P.meshm(CUBE, W(c["x"], y1 + 25.0, zr - SLAB + h * 0.5), 0.0, (c["w"] / 100.0, 0.5, h / 100.0), "Step", mats)


def build_tech_platform(P, L, info, cfg):
    """The 'Technique' service platform on the hidden return leg: an abandoned works corner (the secret)."""
    v = L.by_id["voie"]
    s = L.by_id["secours"]
    yr = info["yr"]
    z = s.z0
    P.at("Station/Technique")
    yb = yr - TECH_W + 20.0         # back wall face
    tf = tm_mats("SM_TableFold_01a")
    if tf is not None:
        P.meshm(TM + "SM_TableFold_01a", W(-4700.0, yb + 230.0, z), 90.0, (1.0, 1.0, 1.0), "Table", tf)
        P.meshm(TM + "SM_TableFold_01b", W(-4250.0, yb + 120.0, z), 15.0, (1.0, 1.0, 1.0), "Table", tm_mats("SM_TableFold_01b"))
        for k, mesh in enumerate(("SM_TarpVertical_01a", "SM_TarpVertical_01b", "SM_TarpVertical_01c")):
            P.meshm(TM + mesh, W(-3300.0, yr - 500.0 - 138.0 * k, z), 0.0, (1.0, 1.0, 1.0), "Tarp", tm_mats(mesh), collision=False)
        P.meshm(TM + "SM_Electricbox_01a", W(-3900.0, yb, z + 120.0), 90.0, (1.0, 1.0, 1.0), "ElectricBox", tm_mats("SM_Electricbox_01a"))
    # Work lamp, flickering, and a dim steady one by the entry
    pieces.point_lamp(P, W(-4500.0, yb + 120.0, v.z1 - 40.0), "Zone.Metro.Line1", -1, cfg["flicker"], intensity=2.0, radius=700.0,
                      temp=3000.0, label="WorkLamp", mesh=None)
    pieces.point_lamp(P, W(-2800.0, yb + 120.0, v.z1 - 40.0), "Zone.Metro.Line1", -1, cfg["steady"], intensity=0.8, radius=500.0,
                      temp=2600.0, label="WorkLamp", mesh=None)
    t = P.spawn(unreal.TargetPoint, W(-4700.0, yb + 230.0, z + 90.0), 0.0, "SecretCache")
    if t:
        t.tags = list(t.tags) + [unreal.Name("Stage0_Secret")]


def build_tunnel_lamps(P, L, pts, info, cfg):
    """Sparse amber lamps along the tunnel walkway (cut with the line), red emergency ones in between."""
    v = L.by_id["voie"]
    N = _vertex_normals(pts)
    n = len(pts)
    acc, made = 0.0, 0
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        if abs(a[1] - info["yc"]) < 1.0 and abs(b[1] - info["yc"]) < 1.0 and info["vx0"] - 1.0 <= min(a[0], b[0]) and max(a[0], b[0]) <= info["vx1"] + 1.0:
            continue
        ln = math.hypot(b[0] - a[0], b[1] - a[1])
        acc += ln
        if acc < 1500.0:
            continue
        acc = 0.0
        made += 1
        p = (a[0] + N[i][0] * 470.0, a[1] + N[i][1] * 470.0)
        # amber safety strip low on the walkway side, on its own during the cut
        pieces.point_lamp(P, W(p[0], p[1], v.z0 + 80.0), "Zone.Metro.Line1", -1, cfg["night_dim"], intensity=0.01, radius=700.0,
                          color=(255, 115, 20), label="TunnelNightLight", mesh=None, start_on=False)
        if made % 2:
            pieces.point_lamp(P, W(p[0], p[1], v.z1 - 60.0), "Zone.Metro.Line1", -1, cfg["steady"], intensity=4.0, radius=650.0,
                              temp=2400.0, label="TunnelLamp", mesh=None)
        else:
            pieces.point_lamp(P, W(p[0], p[1], v.z1 - 60.0), "Zone.Metro.Line1", -1, cfg["emergency"], intensity=0.01, radius=500.0,
                              color=(255, 20, 0), label="TunnelEmergency", mesh=None, start_on=False)
    log("tunnel lamps: %d" % made)


def _spline_distance(sp, loc, fallback):
    try:
        k = sp.find_input_key_closest_to_world_location(unreal.Vector(*loc))
        return sp.get_distance_along_spline_at_spline_input_key(k)
    except Exception as ex:
        log("spline distance via API failed (%s), using %.0f" % (ex, fallback))
        return fallback


def build_station(P, L, cfg=None):
    cfg = cfg or configs()
    v = L.by_id["voie"]
    quai = L.by_id["quai"]
    pts, info = loop_path(L)
    yc, yr = info["yc"], info["yr"]
    # The wagon blueprint's pivot is 90 cm above its floor: the line runs at platform level + 90.
    rail_top = quai.z0 + WAGON_FLOOR
    build_tunnel(P, L, pts, info)
    build_track(P, L, pts)
    build_screen_doors(P, L)
    build_crossing(P, L)
    build_tech_platform(P, L, info, cfg)
    build_tunnel_lamps(P, L, pts, info, cfg)
    P.at("Station")
    # Metro line: closed spline along the track axis, line component tagged Zone.Metro.Line1
    line = P.spawn(unreal.Actor, W(pts[0][0], pts[0][1], rail_top), 0.0, "MetroLine1")
    sp = _add_component(line, unreal.SplineComponent)
    mlc = _add_component(line, unreal.MetroLineComponent)
    if mlc:
        mlc.set_editor_property("zone_type", kit.tag("Zone.Metro.Line1"))
    sp.set_spline_points([unreal.Vector(*W(x, y, rail_top)) for (x, y) in pts], unreal.SplineCoordinateSpace.WORLD, False)
    sp.set_closed_loop(True, True)
    length = sp.get_spline_length()
    # Train: measured from the wagon blueprint
    head_cls = eal.load_blueprint_class(TRAIN_BP)
    wagon_cls = eal.load_blueprint_class(WAGON_BP)
    probe = P.spawn(wagon_cls, W(0.0, yc, rail_top), 0.0, "Train_Wagon")
    wlen, front, half_w = 1800.0, 900.0, 160.0
    if probe:
        # the wagon is dressed with child actors: measure their pivots (meshes reach ~25 cm beyond)
        rel = [c.get_editor_property("relative_location") for c in probe.get_components_by_class(unreal.ChildActorComponent)]
        if rel:
            x0, x1 = min(r.x for r in rel), max(r.x for r in rel)
            wlen = (x1 - x0) + 50.0 + 30.0
            front = x1 + 25.0
            half_w = max(abs(r.y) for r in rel) + 10.0
        log("wagon: %d dressing pieces, length %.0f, front %.0f, half width %.0f" % (len(rel), wlen, front, half_w))
    nwag = 4
    # Quarters station: the train centred on the platform (the head leads in +x)
    qmid = (quai.bbox[0] + quai.bbox[2]) * 0.5
    sx = min(qmid + nwag * wlen * 0.5, quai.bbox[2] - 300.0)
    # The spline starts at the Quarters stop, so the train starts there (its head 3 cm before, at the
    # end of the loop) even if the follower's initial distance is not applied.
    k = next(i for i, p in enumerate(pts) if abs(p[1] - yc) < 1.0 and p[0] > sx + 1.0)
    rot = [(sx, yc)] + pts[k:] + [p for p in pts[:k] if not (abs(p[1] - yc) < 1.0 and abs(p[0] - sx) < 1.0)]
    sp.set_spline_points([unreal.Vector(*W(x, y, rail_top)) for (x, y) in rot], unreal.SplineCoordinateSpace.WORLD, False)
    sp.set_closed_loop(True, True)
    length = sp.get_spline_length()
    st = P.spawn(unreal.MetroStation, W(sx, yc, rail_top), 0.0, "Station_Quartiers")
    # Technique: the front wagon along the service platform (the return leg runs in -x)
    st2 = P.spawn(unreal.MetroStation, W(TECH_X0 + 150.0, yr, rail_top), 180.0, "Station_Technique")
    for s_, dw in ((st, 12.0), (st2, 6.0)):
        s_.attach_to_actor(line, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD,
                           unreal.AttachmentRule.KEEP_WORLD, False)
        s_.set_editor_property("dwell_time", dw)
    dist = 0.0
    head = P.spawn(head_cls, W(sx - 3.0, yc, rail_top), 0.0, "Train_Head")
    wagons = [probe] if probe else []
    for i in range(1, nwag):
        w = P.spawn(wagon_cls, W(0.0, yc, rail_top), 0.0, "Train_Wagon")
        if w:
            wagons.append(w)
    for i, w in enumerate(wagons):
        behind = front + 20.0 if i == 0 else wlen
        w.set_editor_property("desired_distance_behind", behind)
        # editor placement: where the train will stand at the start
        cx = sx - 3.0 - (front + 20.0) - i * wlen
        w.set_actor_location(unreal.Vector(*W(cx, yc, rail_top)), False, False)
    if head:
        for c in head.get_components_by_class(unreal.StaticMeshComponent):
            c.set_visibility(False)
            c.set_hidden_in_game(True)
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        f = head.get_component_by_class(unreal.SplineFollowerComponent)
        if f:
            f.set_editor_property("spline_owner", line)
            f.set_editor_property("initial_distance_along_spline", length - 3.0)
            f.set_editor_property("wagons", wagons)
            f.set_editor_property("stations", [])          # auto-discovered (attached), sorted along the loop
            f.set_editor_property("cruise_speed", 1400.0)
            f.set_editor_property("brake_distance", 2500.0)
        else:
            log("train head has no SplineFollowerComponent")
    log("line: loop %.0f m, wagon %.0f cm x%d (half width %.0f), quarters stop at %.0f cm" % (length / 100.0, wlen, len(wagons), half_w, dist))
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
    _report_overlaps(pts, info, v)
    return st


def _report_overlaps(pts, info, v):
    """Logs foreign actors inside the loop tunnel's bounding box (a hint of clashes with other content)."""
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    lo = W(min(xs) - 500.0, min(ys) - 1000.0, v.z0 - 50.0)
    hi = W(max(xs) + 500.0, max(ys) + 500.0, v.z1 + 50.0)
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    hits = []
    for a in sub.get_all_level_actors():
        if unreal.Name(TAG) in a.tags or isinstance(a, (unreal.LevelInstance,)):
            continue
        try:
            o, e = a.get_actor_bounds(False)
        except Exception:
            continue
        if e.x > 20000 or e.y > 20000:
            continue
        if (o.x + e.x > lo[0] and o.x - e.x < hi[0] and o.y + e.y > lo[1] and o.y - e.y < hi[1] and o.z + e.z > lo[2] and o.z - e.z < hi[2]
                and not (abs(o.y - W(0, info["yc"])[1]) < 1500.0 and info["vx0"] + ORIGIN[0] < o.x < info["vx1"] + ORIGIN[0])):
            hits.append(a.get_actor_label())
    log("foreign actors in the loop's box: %d %s" % (len(hits), hits[:25]))


# ---------------------------------------------------------------------------
# Player start
# ---------------------------------------------------------------------------

def _free_spot(r, radius=40.0, half=92.0):
    """Nearest point to the room centre where the player capsule touches nothing.

    The game mode drops a PlayerStart whose capsule overlaps geometry when it cannot find a
    teleport spot next to it ("FindPlayerStart: ... NO PLAYERSTART"): the cabin centre is
    furnished, so the start must sit in a clear patch of floor.
    """
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    types = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1, unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
    cx, cy = r.center()
    cands = []
    for i in range(-12, 13):
        for j in range(-12, 13):
            x, y = cx + i * 25.0, cy + j * 25.0
            if r.depth(x, y) > radius + 30.0:
                cands.append(((x - cx) ** 2 + (y - cy) ** 2, x, y))
    cands.sort()
    for _, x, y in cands:
        p = unreal.Vector(*W(x, y, r.z0 + half + 4.0))
        hits = unreal.SystemLibrary.capsule_overlap_actors(world, p, radius, half, types, None, [])
        if not hits:
            log("player start: free spot in %s at (%.0f, %.0f), %.0f cm from the centre" % (r.id, x, y, math.hypot(x - cx, y - cy)))
            return (x, y)
        if (x, y) == (cands[0][1], cands[0][2]):
            log("player start: centre of %s blocked by %s" % (r.id, ", ".join(sorted(set(h.get_actor_label() for h in hits)))))
    log("player start: no free spot found in %s, using the centre" % r.id)
    return (cx, cy)


def move_player_start(L):
    r = L.by_id["c_o3"]
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    c = _free_spot(r)
    found = None
    for a in sub.get_all_level_actors():
        if isinstance(a, unreal.PlayerStart):
            before = a.get_actor_location()
            a.modify()
            a.set_actor_location(unreal.Vector(*W(c[0], c[1], r.z0 + 100.0)), False, False)
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0), False)
            # World Partition: a spatially loaded PlayerStart far from the origin is not streamed in
            # yet when the game mode looks for it ("FindPlayerStart: ... NO PLAYERSTART"), so the
            # pawn spawned at the origin, out of the level. Always loaded instead.
            a.set_editor_property("is_spatially_loaded", False)
            log("player start %s (%s): %s -> %s" % (a.get_actor_label(), a.get_class().get_name(), before, a.get_actor_location()))
            found = found or a
    if found is None:
        log("no PlayerStart in the level")
    return found


# ---------------------------------------------------------------------------
# Panoramic lounge furniture
# ---------------------------------------------------------------------------

# yaw that turns each mesh's seat / front toward +X (checked on the captures)
FRONT_YAW = {"SM_Sofa_A": 90.0, "SM_Cube_Chair": 90.0, "SM_Bench_A": 90.0, "SM_Stool": 0.0,
             "SM_Table_A_Extension_A": 90.0, "SM_Table_A_Corner_A": 90.0, "SM_Shelf_A_v2": 90.0}
LOUNGE_STOOL = "/Game/StarterBundle/ModularScifiProps/Meshes/SM_Stool"
LOUNGE_SHELF = "/Game/StarterBundle/ModularScifiProps/Meshes/SM_Shelf_A_v2"
LOUNGE_LAMP = "/Game/StarterBundle/ModularScifiProps/Meshes/SM_TableLamp"


def _bounds(name):
    m = kit.asset(name)
    if m is None:
        return None
    bb = m.get_bounding_box()
    if name not in _bounds_logged:
        _bounds_logged.add(name)
        log("bounds %s min %s max %s" % (name.split("/")[-1], bb.min, bb.max))
    return bb.min, bb.max


_bounds_logged = set()


def build_lounge(P, L):
    """Sofas facing the bay (north, -y) in groups with low tables and rugs, plants along the glass,
    a bar in the back corner. Everything stays clear of the doors and the stair landing."""
    r = L.by_id.get("salon")
    if r is None:
        return
    P.at("Lounge")
    x0, y0, x1, y1 = r.bbox
    z = r.z0
    keep_out = []
    for o in list(L.built()) + list(L.extras):
        if o is r or not r.near(*o.bbox, pad=10.0) or o.z0 > z + 250.0 or o.z1 < z + 50.0:
            continue
        b = o.bbox
        keep_out.append((b[0] - 230.0, b[1] - 230.0, b[2] + 230.0, b[3] + 230.0))

    def free(cx, cy, hx, hy, margin=70.0):
        for (px, py) in ((cx - hx, cy - hy), (cx + hx, cy - hy), (cx - hx, cy + hy), (cx + hx, cy + hy), (cx, cy)):
            if r.depth(px, py) < margin:
                return False
            for k in keep_out:
                if k[0] < px < k[2] and k[1] < py < k[3]:
                    return False
        return True

    placed = [0]

    def put(name, cx, cy, face_yaw, label, material=None, scale=1.0, collision=True, dz=0.0, check=True):
        """face_yaw: world yaw the front of the piece looks to (0 = +x, -90 = -y the bay)."""
        b = _bounds(name)
        if b is None:
            return False
        yaw = face_yaw - FRONT_YAW.get(name.split("/")[-1], 0.0)
        hx = max(b[1].x - b[0].x, b[1].y - b[0].y) * 0.5 * scale
        if check and not free(cx, cy, hx, hx):
            log("lounge: no room for %s at %.0f,%.0f (half size %.0f)" % (name.split("/")[-1], cx, cy, hx))
            return False
        a = math.radians(yaw)
        # centre the bounds on (cx, cy): the pivot is not always in the middle
        mx, my = (b[0].x + b[1].x) * 0.5 * scale, (b[0].y + b[1].y) * 0.5 * scale
        ox = mx * math.cos(a) - my * math.sin(a)
        oy = mx * math.sin(a) + my * math.cos(a)
        P.mesh(name, W(cx - ox, cy - oy, z - b[0].z * scale + dz), yaw, (scale, scale, scale), label=label,
               material=material, collision=collision)
        placed[0] += 1
        return True

    # seating groups facing Saturn, a little back from the glass
    width = x1 - x0
    n = max(1, int((width - 800.0) // 900.0))
    for i in range(n):
        gx = x0 + (i + 0.5) * width / n
        sy = y0 + 620.0
        if not free(gx, sy - 180.0, 260.0, 300.0):
            continue
        rug = MATS_RUGS[i % len(MATS_RUGS)]
        P.mesh("/Engine/BasicShapes/Plane", W(gx, sy - 170.0, z + 6.0), 0.0, (4.6, 3.6, 1.0), label="LoungeRug",
               material=rug, collision=False)
        put("SM_Sofa_A", gx, sy, -90.0, "LoungeSofa", material="MI_Leather_02_Cream_Wrinkled" if i % 2 else "MI_Leather_01_Brown")
        put("SM_Table_C", gx, sy - 190.0, -90.0, "LoungeTable")
        put("SM_Cube_Chair", gx - 230.0, sy - 200.0, 0.0, "LoungeChair", material="MI_Leather_02_Orange_Wrinkled")
        put("SM_Cube_Chair", gx + 230.0, sy - 200.0, 180.0, "LoungeChair", material="MI_Leather_02_Orange_Wrinkled")
    # plants along the bay, between the groups
    for i in range(n + 1):
        px = x0 + i * width / n
        pl = "SM_Planter_B" if i % 2 else "SM_Planter_A"
        px = min(max(px, x0 + 260.0), x1 - 260.0)
        if put(pl, px, y0 + 270.0, -90.0, "LoungePlanter"):
            pb = _bounds(pl)
            # the plant sits in the planter, its base a little under the rim
            put("SM_Tropical_Plant_A" if i % 2 else "SM_Tropical_Plant_B", px, y0 + 270.0, float(37 * i % 360), "LoungePlant",
                collision=False, dz=(pb[1].z - pb[0].z) * 0.8, check=False)
    # a second row of benches, still facing the bay
    for i in range(n):
        put("SM_Bench_A", x0 + (i + 0.5) * width / n, y0 + 1150.0, -90.0, "LoungeBench", material="MI_Leather_01_Black")
    # bar on the east side, mid-depth (the back of the room opens on the ring)
    for (cx, side) in ((x1 - 450.0, -1.0), (x1 - 600.0, -1.0)):
        cy = y0 + 1200.0
        if not free(cx, cy, 300.0, 230.0, margin=40.0):
            continue
        put("SM_Table_A_Extension_A", cx, cy, -90.0, "BarCounter")
        put("SM_Table_A_Extension_A", cx + side * 200.0, cy, -90.0, "BarCounter")
        put("SM_Table_A_Corner_A", cx - side * 200.0, cy, -90.0, "BarCounter")
        for k in range(3):
            put(LOUNGE_STOOL, cx + side * (k - 1) * 120.0, cy - 120.0, 90.0, "BarStool")
        put(LOUNGE_SHELF, cx, cy + 170.0, -90.0, "BarShelf")
        put(LOUNGE_LAMP, cx - 60.0, cy, -90.0, "BarLamp", collision=False, dz=95.0)
        break
    log("lounge: %d pieces in %d groups (%d keep-out zones)" % (placed[0], n, len(keep_out)))


MATS_RUGS = ["MI_Carpet_Design_02", "MI_Carpet_Gradient_01", "MI_Carpet_Design_04"]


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
    todo = sections or ("slabs", "walls", "doors", "stairs", "lamps", "lounge", "sky", "station", "start")
    if "slabs" in todo:
        build_slabs(P, L)
    if "walls" in todo:
        build_walls(P, L)
    if "doors" in todo:
        build_doors(P, L)
    if "stairs" in todo:
        build_stairs(P, L)
    cfg = configs()
    if "lamps" in todo:
        build_lamps(P, L, cfg)
    if "lounge" in todo:
        build_lounge(P, L)
    P.flush()
    if "sky" in todo:
        build_sky(P)
    if "station" in todo:
        build_station(P, L, cfg)
        P.flush()
    if "start" in todo:
        move_player_start(L)
    log("placed %d labelled actors, %d instances" % (P.total(), P.instances))
    if save:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
        # World Partition: modified existing actors (player start, sun) live in their own packages
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
        sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        pk = [x.get_package() for x in sub.get_all_level_actors() if isinstance(x, (unreal.PlayerStart, unreal.DirectionalLight))
              or (isinstance(x, unreal.StaticMeshActor) and x.static_mesh_component.static_mesh
                  and "saturn" in x.static_mesh_component.static_mesh.get_name().lower())]
        unreal.EditorLoadingAndSavingUtils.save_packages(pk, True)
        log("saved")
    return L
