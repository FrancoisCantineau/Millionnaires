"""Finishing pass for L_Quarters: wall modules, pipes and cables, lit screens, traces of the crew.

Everything here is kit dressing on top of the shell built in build.py; the shell pieces it uses
(the hub wall inserts) are declared by hub_inserts() so the walls leave room for them.
Wall attachments, pipes and cables are instanced (see kit.BATCH_LABELS).
"""
import unreal

from . import kit, pieces

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary

SCREEN_DIR = "/Game/Millionnaires/Art/Materials/Quarters/"
SCREEN_MASTER = SCREEN_DIR + "M_Q_Screen"
# The kit's screen materials are far too faint for the level's fixed exposure and have no brightness
# control, so the screens use a small unlit material of our own on the kit's screen textures.
# name -> (texture, tint, intensity, scroll speed)
SCREENS = {
    "MI_Q_Screen_Info": ("T_Screen_01", (0.35, 0.75, 1.0), 22.0, 0.015),
    "MI_Q_Screen_Feed": ("T_Screen_02", (0.45, 0.6, 0.8), 7.0, 0.0),
    "MI_Q_Screen_Text": ("T_Screen_03", (0.3, 0.7, 1.0), 22.0, 0.03),
    "MI_Q_Screen_Green": ("T_Screen_04", (0.3, 1.0, 0.45), 18.0, 0.02),
    "MI_Q_Screen_Orange": ("T_Screen_05", (1.0, 0.45, 0.1), 18.0, 0.01),
    "MI_Q_Screen_Radar": ("T_Screen_01", (0.3, 1.0, 0.6), 15.0, 0.05),
}
# Darker metal for the wall modules outside the lived-in rooms (the kit's are off-white).
DARK_TRIMS = {
    "MI_Trims_01": "MI_Trims_01_Metal_Dark", "MI_Trims_01_Metal": "MI_Trims_01_Metal_Dark",
    "MI_Trims_02": "MI_Trims_02_Metal", "MI_Trims_03": "MI_Trims_03_Metal", "MI_Trims_03_Orange": "MI_Trims_03_Metal",
    "MI_Trims_05_Detail": "MI_Trims_05_Metal", "MI_Smooth_Surface": "MI_Smooth_Surface_Metal_Dark",
    "MI_Large_Panel": "MI_Large_Panel_Metal_Dark", "MI_Trims_04_Gold": "MI_Trims_04_Metal",
}

SHORT = ("SM_Wall_Attachment_Short_A", "SM_Wall_Attachment_Short_B", "SM_Wall_Attachment_Short_C",
         "SM_Wall_Attachment_Feature_Short_A", "SM_Wall_Attachment_Feature_Short_B")
MEDIUM = ("SM_Wall_Attachment_Medium_A", "SM_Wall_Attachment_Medium_B", "SM_Wall_Attachment_Medium_C",
          "SM_Wall_Attachment_Feature_Medium_A", "SM_Wall_Attachment_Feature_Medium_B")


def _screen_master():
    if eal.does_asset_exist(SCREEN_MASTER):
        return eal.load_asset(SCREEN_MASTER)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset("M_Q_Screen", SCREEN_DIR.rstrip("/"), unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    E = unreal
    tex = mel.create_material_expression(mat, E.MaterialExpressionTextureSampleParameter2D, -700, 0)
    tex.set_editor_property("parameter_name", "Screen")
    tex.set_editor_property("texture", kit.asset("T_Screen_01"))
    speed = mel.create_material_expression(mat, E.MaterialExpressionScalarParameter, -1300, 100)
    speed.set_editor_property("parameter_name", "Scroll")
    pan = mel.create_material_expression(mat, E.MaterialExpressionPanner, -1000, 0)
    mel.connect_material_expressions(speed, "", pan, "Speed")
    mel.connect_material_expressions(pan, "", tex, "UVs")
    tint = mel.create_material_expression(mat, E.MaterialExpressionVectorParameter, -700, 300)
    tint.set_editor_property("parameter_name", "Tint")
    inten = mel.create_material_expression(mat, E.MaterialExpressionScalarParameter, -400, 400)
    inten.set_editor_property("parameter_name", "Intensity")
    inten.set_editor_property("default_value", 5.0)
    # Faint scan flicker: 0.9 + 0.1 * sin(time * 9).
    t = mel.create_material_expression(mat, E.MaterialExpressionTime, -900, 600)
    m9 = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -750, 600)
    m9.set_editor_property("const_b", 9.0)
    mel.connect_material_expressions(t, "", m9, "A")
    sn = mel.create_material_expression(mat, E.MaterialExpressionSine, -600, 600)
    mel.connect_material_expressions(m9, "", sn, "")
    fl = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -450, 600)
    fl.set_editor_property("const_b", 0.06)
    mel.connect_material_expressions(sn, "", fl, "A")
    base = mel.create_material_expression(mat, E.MaterialExpressionAdd, -300, 600)
    base.set_editor_property("const_b", 0.94)
    mel.connect_material_expressions(fl, "", base, "A")
    a = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -350, 100)
    mel.connect_material_expressions(tex, "RGB", a, "A")
    mel.connect_material_expressions(tint, "", a, "B")
    b = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -200, 200)
    mel.connect_material_expressions(a, "", b, "A")
    mel.connect_material_expressions(inten, "", b, "B")
    c = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -50, 300)
    mel.connect_material_expressions(b, "", c, "A")
    mel.connect_material_expressions(base, "", c, "B")
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat, False)
    return mat


def ensure_screens():
    """Lit screen material instances. Returns name -> material."""
    master = _screen_master()
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    out = {}
    for name, (tex, tint, inten, scroll) in SCREENS.items():
        path = SCREEN_DIR + name
        if eal.does_asset_exist(path):
            mi = eal.load_asset(path)
        else:
            mi = tools.create_asset(name, SCREEN_DIR.rstrip("/"), unreal.MaterialInstanceConstant,
                                    unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, master)
        mel.set_material_instance_texture_parameter_value(mi, "Screen", kit.asset(tex))
        mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
        mel.set_material_instance_scalar_parameter_value(mi, "Intensity", inten)
        mel.set_material_instance_scalar_parameter_value(mi, "Scroll", scroll)
        mel.update_material_instance(mi)
        eal.save_loaded_asset(mi, False)
        out[name] = mi
    return out


def _mi(name, parent, scalars=None, vectors=None):
    """A material instance of ours under SCREEN_DIR, (re)parented and tuned."""
    path = SCREEN_DIR + name
    if eal.does_asset_exist(path):
        mi = eal.load_asset(path)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, SCREEN_DIR.rstrip("/"), unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, eal.load_asset(parent))
    for k, v in (scalars or {}).items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in (vectors or {}).items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v))
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi, False)
    return mi


PLANET_MASTER = SCREEN_DIR + "M_Q_Planet"


def _planet_master():
    """Banded gas giant (the kit's MAT_Planet_A does not compile in UE 5.7 and renders as the default grid)."""
    if eal.does_asset_exist(PLANET_MASTER):
        return eal.load_asset(PLANET_MASTER)
    E = unreal
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Q_Planet", SCREEN_DIR.rstrip("/"), unreal.Material,
                                                                  unreal.MaterialFactoryNew())
    ex = lambda cls, x, y: mel.create_material_expression(mat, cls, x, y)

    def param(cls, name, value, x, y):
        p = ex(cls, x, y)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", value)
        return p

    lp = ex(E.MaterialExpressionLocalPosition, -1600, 0)
    mz = ex(E.MaterialExpressionComponentMask, -1400, 0)
    for c, v in (("r", False), ("g", False), ("b", True), ("a", False)):
        mz.set_editor_property(c, v)
    mel.connect_material_expressions(lp, "", mz, "")
    noise = ex(E.MaterialExpressionNoise, -1400, 250)
    noise.set_editor_property("scale", 0.02)
    noise.set_editor_property("levels", 3)
    noise.set_editor_property("output_min", -1.0)
    noise.set_editor_property("output_max", 1.0)
    mel.connect_material_expressions(lp, "", noise, "Position")
    bands = param(E.MaterialExpressionScalarParameter, "Bands", 0.12, -1400, -150)
    turb = param(E.MaterialExpressionScalarParameter, "Turbulence", 0.35, -1400, 400)
    zb = ex(E.MaterialExpressionMultiply, -1200, 0)
    mel.connect_material_expressions(mz, "", zb, "A")
    mel.connect_material_expressions(bands, "", zb, "B")
    nt = ex(E.MaterialExpressionMultiply, -1200, 250)
    mel.connect_material_expressions(noise, "", nt, "A")
    mel.connect_material_expressions(turb, "", nt, "B")
    t = ex(E.MaterialExpressionAdd, -1000, 100)
    mel.connect_material_expressions(zb, "", t, "A")
    mel.connect_material_expressions(nt, "", t, "B")
    sn = ex(E.MaterialExpressionSine, -850, 100)
    mel.connect_material_expressions(t, "", sn, "")
    half = ex(E.MaterialExpressionMultiply, -700, 100)
    half.set_editor_property("const_b", 0.5)
    mel.connect_material_expressions(sn, "", half, "A")
    alpha = ex(E.MaterialExpressionAdd, -550, 100)
    alpha.set_editor_property("const_b", 0.5)
    mel.connect_material_expressions(half, "", alpha, "A")
    ca = param(E.MaterialExpressionVectorParameter, "ColorA", unreal.LinearColor(0.22, 0.12, 0.06, 1.0), -550, -200)
    cb = param(E.MaterialExpressionVectorParameter, "ColorB", unreal.LinearColor(0.55, 0.45, 0.33, 1.0), -550, -50)
    lerp = ex(E.MaterialExpressionLinearInterpolate, -350, 0)
    mel.connect_material_expressions(ca, "", lerp, "A")
    mel.connect_material_expressions(cb, "", lerp, "B")
    mel.connect_material_expressions(alpha, "", lerp, "Alpha")
    mel.connect_material_property(lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = param(E.MaterialExpressionScalarParameter, "Roughness", 0.9, -350, 250)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    spec = param(E.MaterialExpressionScalarParameter, "Specular", 0.15, -350, 350)
    mel.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    # Thin atmosphere on the limb.
    fr = ex(E.MaterialExpressionFresnel, -550, 500)
    fr.set_editor_property("exponent", 5.0)
    atmo = param(E.MaterialExpressionVectorParameter, "Atmosphere", unreal.LinearColor(0.02, 0.05, 0.12, 1.0), -550, 650)
    em = ex(E.MaterialExpressionMultiply, -350, 550)
    mel.connect_material_expressions(fr, "", em, "A")
    mel.connect_material_expressions(atmo, "", em, "B")
    mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat, False)
    return mat


def ensure_space():
    """Planet and star field seen from the observation lounge. Returns (planet, stars)."""
    _planet_master()
    planet = _mi("MI_Q_Planet", PLANET_MASTER, {"Bands": 0.14, "Turbulence": 0.3},
                 {"ColorA": (0.20, 0.11, 0.055, 1.0), "ColorB": (0.52, 0.43, 0.32, 1.0), "Atmosphere": (0.02, 0.05, 0.12, 1.0)})
    moon = _mi("MI_Q_Moon", PLANET_MASTER, {"Bands": 0.0, "Turbulence": 1.5},
               {"ColorA": (0.10, 0.10, 0.11, 1.0), "ColorB": (0.32, 0.31, 0.30, 1.0), "Atmosphere": (0.0, 0.0, 0.0, 1.0)})
    stars = _mi("MI_Q_Stars", "/Game/Galaxy/Materials/Background/MI_Stars",
                {"Galaxy_Brightness": STARS_GAIN, "StarTiling": 10.0},
                {"StarColor": (STARS_GAIN, STARS_GAIN, STARS_GAIN * 1.1, 1.0)})
    return planet, moon, stars


STARS_GAIN = 10.0


class Dresser(object):
    def __init__(self, q):
        self.q = q
        self.P = q.P
        self.rng = q.rng
        self.screens = ensure_screens()
        self.stats = {"attachments": 0, "screens": 0, "props": 0}

    # ------------------------------------------------------------------
    # Helpers
    # ------------------------------------------------------------------

    def attach(self, mesh, axis, fixed, s0, length, z, n, **kw):
        kw.setdefault("remap", DARK_TRIMS)
        pieces.attach(self.P, mesh, axis, fixed, s0, length, z, n, **kw)
        self.stats["attachments"] += 1

    def screen(self, loc, yaw, frame_scale, mat="MI_Q_Screen_Info", depth=19.5):
        """A Large_Screen_A frame with a lit Screen_A inside it."""
        P = self.P
        P.mesh("SM_Large_Screen_A", loc, yaw, (frame_scale,) * 3, label="Screen")
        import math
        fx, fy = math.cos(math.radians(yaw + 90.0)), math.sin(math.radians(yaw + 90.0))   # local +Y
        sx, sy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))                   # local +X
        o = depth * frame_scale
        c = (loc[0] + fx * o + sx * 2.0 * frame_scale, loc[1] + fy * o + sy * 2.0 * frame_scale, loc[2] - 1.0 * frame_scale)
        P.mesh("SM_Screen_A", c, yaw, (frame_scale * 0.99, 1.0, frame_scale * 0.95), label="ScreenFace",
               material=self.screens.get(mat), collision=False, shadow=False)
        self.stats["screens"] += 1

    def lit(self, mesh, screen_mesh, loc, yaw, scale=(1, 1, 1), mat="MI_Q_Screen_Text", cull=0.0, **kw):
        """A kit monitor / console and its screen part (same pivot) with a lit screen material."""
        self.P.mesh(mesh, loc, yaw, scale, cull=cull, **kw)
        self.P.mesh(screen_mesh, loc, yaw, scale, material=self.screens.get(mat), collision=False, shadow=False,
                    cull=cull, label="ScreenFace")
        self.stats["screens"] += 1

    def prop(self, mesh, loc, yaw=0.0, scale=(1, 1, 1), **kw):
        kw.setdefault("cull", 3000.0)
        self.P.mesh(mesh, loc, yaw, scale, **kw)
        self.stats["props"] += 1

    def bp(self, name, loc, yaw=0.0, label=None):
        a = self.P.bp(name, loc, yaw, label=label)
        self.stats["props"] += 1
        return a

    def pipes(self, axis, fixed, s0, s1, z, n, mesh="SM_Pipe_Thick_Medium_A", out=25.0, piece=200.0):
        """A horizontal pipe run along a wall, 'out' cm off the face."""
        nx, ny = pieces._normal(axis, n)
        x = s0
        while x + piece <= s1 + 1.0:
            loc = pieces._loc(axis, fixed, x, z)
            yaw = 0.0 if axis == "x" else 90.0
            self.P.mesh(mesh, (loc[0] + nx * out, loc[1] + ny * out, loc[2]), yaw, label="PipeRun", collision=False,
                        shadow=False, cull=6000.0)
            x += piece

    # ------------------------------------------------------------------
    # Hub
    # ------------------------------------------------------------------

    @staticmethod
    def hub_inserts(k):
        """Wall modules built into the hub walls (cut dicts for pieces.wall), per wall."""
        tech = lambda a: {"s0": a, "s1": a + 150.0, "kind": "insert", "mesh": "SM_Wall_Tech_A", "len": 150.0}
        deep = lambda a, m: {"s0": a, "s1": a + 200.0, "kind": "insert", "mesh": m, "len": 200.0}
        north = [tech(-760.0), tech(610.0)]
        east = [deep(350.0, "SM_Wall_Feature_Display" if k == 2 else "SM_Wall_Pipes_A"), deep(-600.0, "SM_Wall_Pipes_B")]
        west = [deep(400.0, "SM_Wall_Pipes_B" if k != 3 else "SM_Wall_Feature_Display"), tech(-560.0)]
        south = [tech(560.0)] if k == 1 else [deep(150.0, "SM_Wall_Pipes_A"), tech(550.0)]
        return {"n": north, "e": east, "w": west, "s": south}

    def hub(self, k, z, HUB, DECK_H, EXIT_X):
        P = self.P.at("Hub/Deck%d/Dressing" % k)
        rng = self.rng
        # Accent modules either side of the elevators, pilasters at the wing and stair doorways.
        self.attach("SM_Wall_Attachment_Feature_Medium_B", "x", HUB, -600.0, 200.0, z, -1)
        self.attach("SM_Wall_Attachment_Feature_Medium_A", "x", HUB, 400.0, 200.0, z, -1)
        for (axis, fixed, n) in (("y", HUB, -1), ("y", -HUB, +1)):
            pieces.pillar(P, axis, fixed, 200.0, z, n, remap=DARK_TRIMS)
            pieces.pillar(P, axis, fixed, -250.0, z, n, remap=DARK_TRIMS)
        pieces.pillar(P, "x", -HUB, -300.0, z, +1, remap=DARK_TRIMS)
        pieces.pillar(P, "x", -HUB, -750.0, z, +1, remap=DARK_TRIMS)
        # East wall.
        self.attach(rng.choice(SHORT), "y", HUB, -360.0, 100.0, z, -1)
        self.attach(rng.choice(SHORT), "y", HUB, 600.0, 100.0, z, -1)
        # West wall (the refectory counter is in the north-west corner of deck 1).
        self.attach(rng.choice(SHORT), "y", -HUB, -370.0, 100.0, z, +1)
        self.attach(rng.choice(SHORT), "y", -HUB, 270.0, 100.0, z, +1)
        self.attach(rng.choice(MEDIUM), "y", -HUB, -780.0, 200.0, z, +1)
        if k != 1:
            self.attach(rng.choice(SHORT), "y", -HUB, 650.0, 100.0, z, +1)
        # South wall.
        if k == 1:
            self.attach("SM_Wall_Attachment_Medium_B", "x", -HUB, -200.0, 200.0, z, +1)
        else:
            self.attach(rng.choice(MEDIUM), "x", -HUB, -250.0, 200.0, z, +1)
            self.attach(rng.choice(SHORT), "x", -HUB, 400.0, 100.0, z, +1)
        # Pipe runs high on the walls, under the next deck.
        for zz, mesh, out in ((z + 345.0, "SM_Pipe_Thick_Medium_A", 26.0), (z + 390.0, "SM_Pipe_Medium_A", 18.0)):
            self.pipes("y", HUB, -HUB, HUB, zz, -1, mesh, out)
            self.pipes("y", -HUB, -HUB, HUB, zz, +1, mesh, out)
            if k == 1:
                self.pipes("x", -HUB, -HUB, EXIT_X - 200.0, zz, +1, mesh, out)
                self.pipes("x", -HUB, EXIT_X + 210.0, HUB, zz, +1, mesh, out)
            else:
                self.pipes("x", -HUB, -HUB, HUB, zz, +1, mesh, out)
        for (axis, fixed, n, s) in (("y", HUB, -1, 610.0), ("y", -HUB, +1, -610.0)):
            (x, y), yaw = pieces.on_wall(axis, fixed, s, n, 26.0)
            P.mesh("SM_Pipe_Valve", (x, y, z + 345.0), yaw, label="Valve", collision=False, cull=3000.0)
        # Screens by the elevators (deck 1 has the big one of the common room).
        if k == 1:
            self.screen((0.0, HUB - 20.0, z + 210.0), 180.0, 1.6, "MI_Q_Screen_Feed")
        else:
            self.screen((0.0, HUB - 20.0, z + 175.0), 180.0, 1.0, "MI_Q_Screen_Info")
            self.attach("SM_Wall_Attachment_Short_C", "x", HUB, -200.0, 100.0, z, -1)
        # Signs.
        pieces.sign(P, "MI_Decal_Sign_Emergency_Exit", "x", -HUB, -180.0, z + 200.0, +1, size=40.0)

    def hub_life(self, z, HUB):
        """Deck 1 common room and refectory: what the crew left lying around."""
        P = self.P.at("Hub/Deck1/Life")
        rng = self.rng
        # Low table in front of the screen, sofas with cushions.
        for (x, y) in ((-25.0, 590.0), (30.0, 615.0)):
            self.prop("SM_Cup_A", (x, y, z + 45.0), collision=False, cull=2000.0)
        self.prop("SM_Paper_Stack_A", (-5.0, 620.0, z + 45.0), 25.0, collision=False, cull=2000.0)
        self.prop("SM_Keyboard_B", (40.0, 580.0, z + 45.0), -20.0, collision=False, cull=2000.0)
        for (x, y, yaw) in ((-70.0, 470.0, 10.0), (60.0, 465.0, -25.0)):
            self.prop("SM_Cushion_A", (x, y, z + 52.0), yaw, collision=False, cull=2500.0)
        self.prop("SM_Cushion_A", (600.0, -560.0, z + 52.0), 80.0, collision=False, cull=2500.0)
        self.prop("SM_Cushion_A", (-480.0, 600.0, z + 8.0), 40.0, (1.0, 1.0, 1.0), roll=12.0, collision=False, cull=2500.0)
        for (x, y) in ((250.0, 300.0), (330.0, 380.0)):
            self.prop("SM_Cube_Chair", (x, y, z), rng.uniform(0, 90))
        # A chair knocked over in the refectory, another pushed away from its table.
        self.prop("SM_Chair_B", (-520.0, -230.0, z + 30.0), 35.0, roll=90.0)
        self.prop("SM_Chair_B", (-300.0, 220.0, z), 150.0)
        self.prop("SM_Vacuum_A", (-180.0, -560.0, z), 60.0)
        # Paper and cups on the counter, a tablet left on the floor.
        self.prop("SM_Paper_Stack_A", (-460.0, 735.0, z + 121.0), 12.0, collision=False, cull=2000.0)
        self.prop("SM_Monitor_F", (-520.0, 735.0, z + 121.0), 180.0, collision=False, cull=2000.0)
        self.prop("SM_Paper_Stack_A", (150.0, -250.0, z + 1.0), 70.0, collision=False, cull=1500.0)
        # Extinguisher and first aid by the exit.
        self.bp("BP_Fire_Extinguisher_A", (EXIT_SIDE_X, -HUB + 16.0, z + 85.0), 0.0, label="Extinguisher")
        pieces.sign(P, "MI_Decal_Sign_Fire_Extinguisher", "x", -HUB, EXIT_SIDE_X, z + 175.0, +1)
        # Speakers for the ambient music (deck 1 circuit).
        for (x, y, yaw) in ((HUB - 15.0, -650.0, 180.0), (-HUB + 15.0, 650.0, 0.0)):
            sp = self.bp("/Game/Millionnaires/World/Speakers/BP_Speaker", (x, y, z + 290.0), yaw, label="Speaker")
            if sp:
                sp.set_editor_property("zone_type", kit.tag("Zone.Quarter.Deck1"))
        # The maintenance drone hovering in the shaft.
        self.bp("BP_SM_Drone_A_Activated", (180.0, -140.0, 680.0), 30.0, label="Drone")

    # ------------------------------------------------------------------
    # Corridors
    # ------------------------------------------------------------------

    def corridor(self, k, s, z, X, CORR, CH, HUB, SLOT0, SLOT, WING_END):
        """Wall modules in the gaps between the cabin doors, cables under the ceiling, crew traces."""
        P = self.P.at("Deck%d/%s/Dressing" % (k, "East" if s > 0 else "West"))
        rng = self.rng
        plant_gap = rng.randrange(1, 5)
        for side in (1, -1):
            n = -side
            # First stretch, from the hub doorway to the first cabin.
            a, b = X(s, HUB + 45.0, HUB + 245.0)
            self.attach(rng.choice(MEDIUM), "x", side * CORR, a, 200.0, z, n)
            for g in range(5):
                g0 = SLOT0 + g * SLOT + 450.0
                a, b = X(s, g0, g0 + 100.0)
                if side < 0 and g == 1:
                    # Extinguisher gap.
                    (x, y), yaw = pieces.on_wall("x", side * CORR, (a + b) * 0.5, n, 16.0)
                    self.bp("BP_Fire_Extinguisher_A", (x, y, z + 85.0), yaw - 90.0, label="Extinguisher")
                    pieces.sign(P, "MI_Decal_Sign_Fire_Extinguisher", "x", side * CORR, (a + b) * 0.5, z + 175.0, n)
                    continue
                if side > 0 and g == plant_gap:
                    (x, y), _yaw = pieces.on_wall("x", side * CORR, (a + b) * 0.5, n, 58.0)
                    self.prop("SM_Planter_E", (x, y, z), 0.0)
                    self.prop("SM_Tropical_Plant_B", (x, y, z + 55.0), rng.uniform(0, 360), collision=False)
                    continue
                r = rng.random()
                if r < 0.72:
                    self.attach(rng.choice(SHORT), "x", side * CORR, a, 100.0, z, n)
                elif r < 0.88:
                    (x, y), yaw = pieces.on_wall("x", side * CORR, (a + b) * 0.5, n, 0.0)
                    P.mesh(rng.choice(("SM_Tech_C", "SM_Tech_D", "SM_Tech_B")), (x, y, z + rng.uniform(120.0, 160.0)),
                           yaw - 90.0, label="TechPanel", collision=False, cull=2500.0)
        # Cables sagging under the ceiling, one run on each side of the lamps.
        for yy in (-140.0, 135.0):
            x = HUB + 30.0
            while x + 205.0 <= WING_END - 20.0:
                xs = X(s, x) if s > 0 else X(s, x + 205.0)
                P.mesh("SM_Wire_D", (xs, yy, z + CH - 1.0), 0.0, (1.0, 1.0, rng.uniform(0.6, 1.2)), label="Cable",
                       collision=False, shadow=False, cull=4000.0)
                x += 205.0
        # Security camera at the far end, a cleaning robot or a crate trolley somewhere.
        P.mesh("SM_Security_Camera_A", (X(s, WING_END - 60.0), 0.0, z + CH), 0.0, roll=180.0, label="Camera",
               collision=False, cull=4000.0)
        x = X(s, rng.uniform(HUB + 600.0, WING_END - 600.0))
        if rng.random() < 0.5:
            self.prop("SM_Vacuum_A", (x, rng.uniform(-80.0, 80.0), z), rng.uniform(0, 360))
        else:
            y = rng.choice((-1, 1)) * (CORR - 70.0)
            self.prop("SM_Crate_A", (x, y, z), rng.uniform(-10, 10))
            self.prop("SM_Crate_B", (x + rng.uniform(-8, 8), y, z + 62.0), rng.uniform(-25, 25))
        if rng.random() < 0.5:
            self.prop("SM_Paper_Stack_A", (X(s, rng.uniform(HUB + 400.0, WING_END - 400.0)), rng.uniform(-150, 150), z + 1.0),
                      rng.uniform(0, 360), collision=False, cull=1500.0)

    # ------------------------------------------------------------------
    # Rooms
    # ------------------------------------------------------------------

    def cabin(self, xa, xb, ya, yb, z, side, desk_x, desk_y, cx):
        """A wall module on the side wall away from the desk and a lit monitor on the desk."""
        mid = (ya + yb) * 0.5 - side * 60.0
        if desk_x < cx:
            self.attach(self.rng.choice(MEDIUM), "y", xb, mid - 100.0, 200.0, z, -1, remap=None)
        else:
            self.attach(self.rng.choice(MEDIUM), "y", xa, mid - 100.0, 200.0, z, +1, remap=None)
        yaw = 90.0 if desk_x < cx else -90.0
        self.lit("SM_Monitor_E", "SM_Monitor_E_Screen", (desk_x, desk_y + 10.0, z + 77.0), yaw, (0.6, 0.6, 0.6),
                 self.rng.choice(("MI_Q_Screen_Text", "MI_Q_Screen_Green", "MI_Q_Screen_Info")), cull=2500.0,
                 collision=False, label="Monitor")


EXIT_SIDE_X = 520.0
