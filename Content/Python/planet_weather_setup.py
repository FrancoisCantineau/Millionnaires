"""Unreal console: py planet_weather_setup.py [--dry] [--rebuild-material] [--place]

Creates the content that goes with the PlanetWeather plugin (compile the C++ first). Never
overwrites an existing asset, except the shell material with --rebuild-material. Summary in the
Output Log (category LogPython). Written without the editor at hand: a property that was renamed is
reported and skipped, the rest goes on.

  /Game/10-Arts/Materials/PlanetWeather/M_PlanetWeatherShell     animated shell drawn over the planet
  /Game/10-Arts/Materials/PlanetWeather/MPC_PlanetWeather        global parameters (windows, screens)
  /Game/30-Game_Settings/Data/PlanetWeather/DA_Weather_*         six weather events, French texts
  /Game/30-Game_Settings/Data/PlanetWeather/DA_Incident_*        two ship incidents the weather causes

--place: in the level that is open (L_TestProcedural1), adds a Planet Weather Rig wired to the
Saturn mesh, the sun and the "SaturnShine" light, and makes both lights Movable. Save the level after.

Project Settings already point to these paths (Config/DefaultGame.ini), nothing else to set.
Tuning the look: select the rig, Planet Weather|Preview (storm, aurora, haze, strikes) and
Planet Weather|Shell (Emissive Scale); finer settings are the material's own parameters (CloudScale,
SwirlTwist, FlowRate, StormBrightness, AuroraLatitude...) on a material instance put in the rig's Shell Material.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
REBUILD_MATERIAL = "--rebuild-material" in sys.argv
PLACE = "--place" in sys.argv

MAT_DIR = "/Game/10-Arts/Materials/PlanetWeather"
DATA_DIR = "/Game/30-Game_Settings/Data/PlanetWeather"
SHELL = MAT_DIR + "/M_PlanetWeatherShell"
MPC = MAT_DIR + "/MPC_PlanetWeather"

report = []


def log(msg):
    unreal.log("[weather] " + msg)
    report.append(msg)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return unreal.GameplayTag()


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    if not names:
        return container
    try:
        if container.import_text("(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)):
            return container
    except Exception:
        pass
    log("  ! could not build tag container %s: set it by hand" % ", ".join(names))
    return container


TEXT_KEYS = {"display_name", "description", "title", "resolution_hint", "announcement"}


def set_props(obj, props):
    for key, value in props.items():
        if key in TEXT_KEYS and isinstance(value, str):
            value = game_text.text(value)
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            log("  ! %s.%s: %s" % (type(obj).__name__, key, exc))


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def v2(x, y):
    return unreal.Vector2D(x, y)


def color(r, g, b):
    return unreal.LinearColor(r, g, b, 1.0)


# --------------------------------------------------------------------------------------------
# 1. Shell material
# --------------------------------------------------------------------------------------------
# One Custom node does the whole look (HLSL below); parameters feed it. Blend mode Alpha Composite:
# clouds hide the planet by their opacity, flashes and aurorae simply add light.

HLSL = r"""
struct PWF
{
    float H(float3 p)
    {
        p = frac(p * 0.3183099 + 0.1);
        p *= 17.0;
        return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
    }
    float N3(float3 x)
    {
        float3 i = floor(x);
        float3 f = frac(x);
        f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(lerp(H(i), H(i + float3(1, 0, 0)), f.x),
                         lerp(H(i + float3(0, 1, 0)), H(i + float3(1, 1, 0)), f.x), f.y),
                    lerp(lerp(H(i + float3(0, 0, 1)), H(i + float3(1, 0, 1)), f.x),
                         lerp(H(i + float3(0, 1, 1)), H(i + float3(1, 1, 1)), f.x), f.y), f.z);
    }
    float Fbm(float3 p)
    {
        float a = 0.5;
        float s = 0.0;
        for (int k = 0; k < 5; k++)
        {
            s += a * N3(p);
            p = p * 2.02 + float3(1.7, 9.2, 3.1);
            a *= 0.5;
        }
        return s;
    }
    float3 Rot(float3 v, float3 axis, float ang)
    {
        float c = cos(ang);
        float s = sin(ang);
        return v * c + cross(axis, v) * s + axis * dot(axis, v) * (1.0 - c);
    }
};
PWF F;
float3 n = normalize(N);
float3 pole = normalize(PoleAxis + float3(0.0, 0.0, 1e-5));
float3 sun = normalize(SunDir + float3(0.0, 0.0, 1e-5));
float lat = dot(n, pole);
float dayRaw = saturate(dot(n, sun) * 3.0 + 0.25);
float lit = dayRaw * SunAmount;
float night = 1.0 - lit;
float rim = pow(1.0 - saturate(dot(n, normalize(V))), 3.0);

// Storm: a swirling head and a tail wrapped along its latitude band (Saturn's great white spots).
float3 sc = normalize(StormCenter + float3(0.0, 0.0, 1e-5));
float d = dot(n, sc);
float cs = cos(StormSize);
float head = smoothstep(cs, lerp(cs, 1.0, 0.6), d);
float latC = dot(sc, pole);
float bw = max(StormBandWidth, 0.01);
float bt = (asin(clamp(lat, -1.0, 1.0)) - asin(clamp(latC, -1.0, 1.0))) / bw;
float band = exp(-bt * bt) * StormBand;
// Flow in two layers that restart in turn (half a cycle apart) and cross-fade: the swirl never winds up.
float ph1 = frac(T * FlowRate);
float ph2 = frac(T * FlowRate + 0.5);
float w2 = abs(ph1 * 2.0 - 1.0);
float headW = max(1.0 - cs, 0.002);
float twist = SwirlTwist * exp(-(1.0 - d) / headW);
float drift = 0.25 * (1.0 - lat * lat);
float3 q1 = F.Rot(F.Rot(n, sc, ph1 * twist), pole, ph1 * drift);
float3 q2 = F.Rot(F.Rot(n, sc, ph2 * twist), pole, ph2 * drift) + float3(7.3, 1.9, 4.4);
float l1 = F.Fbm(q1 * CloudScale) * 0.75 + F.Fbm(q1 * CloudScale * 2.6 + 4.0) * 0.35;
float l2 = F.Fbm(q2 * CloudScale) * 0.75 + F.Fbm(q2 * CloudScale * 2.6 + 4.0) * 0.35;
float cloud = saturate((lerp(l1, l2, w2) - 0.38) * 3.5);
float cloudA = cloud * saturate(max(head, band)) * StormAmount * (1.0 - 0.6 * rim);
float3 stormCol = StormColor * StormBrightness * (0.04 + lit);

// Lightning: a bright patch at the strike that lights the clouds from inside, mostly seen at night.
float3 ld = normalize(LightningDir + float3(0.0, 0.0, 1e-5));
float ldot = saturate(dot(n, ld));
float spot = pow(ldot, 900.0) * 6.0 + pow(ldot, 150.0) * 0.4;
float flash = LightningFlash * spot * (0.35 + 0.65 * cloud) * (0.3 + 0.7 * night);
float3 flashCol = LightningColor * flash * LightningBrightness;

// Aurorae: rings near both poles, rippling curtains, brighter on the night side and at the limb.
float rt = (abs(lat) - AuroraLatitude) / max(AuroraWidth, 0.002);
float ring = exp(-rt * rt);
float curtain = F.N3(n * 28.0 + pole * T * 0.25);
float rays = 0.45 + 0.55 * F.N3(n * 70.0 + T * 0.6);
float aur = ring * (0.4 + 0.6 * curtain) * rays * AuroraAmount * (0.35 + 0.65 * night + rim * 2.0);
float3 aurCol = AuroraColor * aur * AuroraBrightness;

// Veil: a tint over the whole disc, thicker at the limb.
float hazeA = HazeAmount * (0.25 + 0.35 * rim);
float3 hazeCol = HazeColor * (0.05 + lit);

float alpha = saturate(cloudA * 0.9 + hazeA);
float3 col = stormCol * cloudA * 0.9 + hazeCol * hazeA + flashCol + aurCol;
return float4(col * EmissiveScale, alpha);
"""

# (name, kind, default) in the order of the Custom node's inputs. "N", "V", "T" are wired to engine nodes.
SCALARS = [
    ("SunAmount", 1.0), ("StormAmount", 0.0), ("StormSize", 0.35), ("StormBand", 0.3), ("StormBandWidth", 0.14),
    ("AuroraAmount", 0.0), ("AuroraLatitude", 0.965), ("AuroraWidth", 0.02), ("AuroraBrightness", 3.0),
    ("HazeAmount", 0.0), ("LightningFlash", 0.0), ("LightningBrightness", 8.0),
    ("CloudScale", 9.0), ("SwirlTwist", 1.5), ("FlowRate", 0.008), ("StormBrightness", 1.6), ("EmissiveScale", 4.0),
]
VECTORS = [
    ("PoleAxis", (0.0, 0.0, 1.0)), ("SunDir", (0.0, 0.0, 1.0)), ("StormCenter", (1.0, 0.0, 0.0)),
    ("StormColor", (1.0, 0.96, 0.88)), ("AuroraColor", (0.35, 1.0, 0.55)), ("HazeColor", (1.0, 0.8, 0.6)),
    ("LightningDir", (1.0, 0.0, 0.0)), ("LightningColor", (0.75, 0.85, 1.0)),
]


def custom_input(name):
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", name)
    return ci


def build_shell_material():
    exists = unreal.EditorAssetLibrary.does_asset_exist(SHELL)
    if exists and not REBUILD_MATERIAL:
        log("= %s exists (--rebuild-material to rebuild it)" % SHELL)
        return
    if DRY:
        log("+ would build %s" % SHELL)
        return
    mel = unreal.MaterialEditingLibrary
    if exists:
        mat = unreal.load_asset(SHELL)
        mel.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_PlanetWeatherShell", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        log("! could not create %s" % SHELL)
        return

    set_props(mat, {
        "blend_mode": unreal.BlendMode.BLEND_ALPHA_COMPOSITE,
        "shading_model": unreal.MaterialShadingModel.MSM_UNLIT,
        "two_sided": False,
    })

    custom = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -200, 0)
    names = ["N", "V", "T"] + [s[0] for s in SCALARS] + [v[0] for v in VECTORS]
    set_props(custom, {
        "code": HLSL,
        "description": "Planet weather",
        "output_type": unreal.CustomMaterialOutputType.CMOT_FLOAT4,
        "inputs": [custom_input(n) for n in names],
    })

    y = -600
    for engine_cls, pin in ((unreal.MaterialExpressionVertexNormalWS, "N"),
                            (unreal.MaterialExpressionCameraVectorWS, "V"),
                            (unreal.MaterialExpressionTime, "T")):
        node = mel.create_material_expression(mat, engine_cls, -700, y)
        if not mel.connect_material_expressions(node, "", custom, pin):
            log("  ! could not wire %s" % pin)
        y += 80
    for name, default in SCALARS:
        node = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, y)
        set_props(node, {"parameter_name": name, "default_value": default})
        if not mel.connect_material_expressions(node, "", custom, name):
            log("  ! could not wire %s" % name)
        y += 80
    for name, rgb in VECTORS:
        node = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, y)
        set_props(node, {"parameter_name": name, "default_value": color(*rgb)})
        if not mel.connect_material_expressions(node, "", custom, name):
            log("  ! could not wire %s" % name)
        y += 110

    rgb = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, 150, -60)
    set_props(rgb, {"r": True, "g": True, "b": True, "a": False})
    alpha = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, 150, 80)
    set_props(alpha, {"r": False, "g": False, "b": False, "a": True})
    mel.connect_material_expressions(custom, "", rgb, "")
    mel.connect_material_expressions(custom, "", alpha, "")
    mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)

    mel.recompile_material(mat)
    save(SHELL)
    log("+ %s built (%d parameters). Check the Output Log for shader errors." % (SHELL, len(names) - 3))


def build_parameter_collection():
    if unreal.EditorAssetLibrary.does_asset_exist(MPC):
        log("= %s exists" % MPC)
        return
    if DRY:
        log("+ would create %s" % MPC)
        return
    mpc = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "MPC_PlanetWeather", MAT_DIR, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    if not mpc:
        log("! could not create %s" % MPC)
        return
    scalars = []
    for name in ("WeatherInterference", "WeatherLightningFlash", "WeatherDarkness", "WeatherStorm", "WeatherAurora", "WeatherSunFlare"):
        try:
            p = unreal.CollectionScalarParameter()
            p.set_editor_property("parameter_name", name)
            p.set_editor_property("default_value", 0.0)
            scalars.append(p)
        except Exception as exc:
            log("  ! %s: add it by hand in %s (%s)" % (name, MPC, exc))
    if scalars:
        set_props(mpc, {"scalar_parameters": scalars})
    save(MPC)
    log("+ %s (%d scalars)" % (MPC, len(scalars)))


# --------------------------------------------------------------------------------------------
# 2. Incidents the weather causes (Project Settings > Planet Weather - Ship > Incident Rules)
# --------------------------------------------------------------------------------------------

def make_data_asset(name, cls):
    path = "%s/%s" % (DATA_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("= %s exists" % path)
        return None
    if DRY:
        log("+ would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", cls)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DATA_DIR, cls, factory)
    if not asset:
        log("! could not create %s" % path)
    return asset


def build_incidents():
    cls = getattr(unreal, "IncidentDefinition", None)
    if cls is None:
        log("! IncidentDefinition missing (ShipWorld not compiled?): incidents skipped")
        return
    surge = make_data_asset("DA_Incident_WeatherSurge", cls)
    if surge:
        set_props(surge, {
            "incident_tag": make_tag("Incident.Power"),
            "title": "Surtension magnétique",
            "description": "La tempête a fait sauter les disjoncteurs de la zone : plus de courant, plus de lumière.",
            "resolution_hint": "Réarmer le panneau électrique de la zone.",
            "initial_severity": unreal.ShipIncidentSeverity.MINOR,
            "affected_systems": tag_container("Incident.AffectsSystem.Power", "Incident.AffectsSystem.Light"),
            "announcement": "Surtension détectée. Coupure de courant dans une zone.",
        })
        # A Dispatch team only repairs a Major power cut: left alone, this one becomes one.
        surge_stage = unreal.IncidentEscalationStage()
        set_props(surge_stage, {
            "after_seconds": 300.0,
            "severity": unreal.ShipIncidentSeverity.MAJOR,
            "announcement": "La surtension a endommagé le circuit de la zone.",
        })
        set_props(surge, {"escalation": [surge_stage]})
        save(surge.get_path_name())
        log("+ DA_Incident_WeatherSurge")
    breach = make_data_asset("DA_Incident_HullImpact", cls)
    if breach:
        set_props(breach, {
            "incident_tag": make_tag("Incident.HullBreach"),
            "title": "Impact sur la coque",
            "description": "Un débris des anneaux a percé la coque. Les portes étanches de la zone se sont fermées.",
            "resolution_hint": "Colmater la brèche sur place.",
            "initial_severity": unreal.ShipIncidentSeverity.MAJOR,
            "affected_systems": tag_container("Incident.AffectsSystem.Door"),
            "announcement": "Impact sur la coque. Fermeture des portes étanches.",
        })
        save(breach.get_path_name())
        log("+ DA_Incident_HullImpact")


# --------------------------------------------------------------------------------------------
# 3. Weather events
# --------------------------------------------------------------------------------------------

def effect(tag, amount):
    value = unreal.PlanetWeatherEffect()
    set_props(value, {"effect": make_tag("PlanetWeather.Effect." + tag), "amount": amount})
    return value


EVENTS = [
    ("DA_Weather_MagneticStorm", {
        "kind": "MagneticStorm",
        "display_name": "Tempête magnétique",
        "description": "Des aurores s'allument aux pôles. Écrans, radio et lampes grésillent ; les créatures s'agitent.",
        "weight": 1.2, "min_day": 1, "cooldown_hours": 12.0,
        "forecast_lead_hours": v2(1.0, 2.0), "duration_hours": v2(3.0, 6.0),
        "ramp_in_fraction": 0.2, "ramp_out_fraction": 0.35, "gustiness": 0.45,
        "effects": [("Aurora", 1.0), ("Interference", 0.9), ("Agitation", 0.7), ("Dread", 0.4), ("Haze", 0.2)],
        "glitch_interval_seconds": v2(5.0, 15.0),
        "tint": color(0.6, 0.9, 1.0), "aurora_color": color(0.3, 1.0, 0.5),
    }),
    ("DA_Weather_GreatWhiteStorm", {
        "kind": "GreatWhiteStorm",
        "display_name": "Grande tempête blanche",
        "description": "Un orage géant se lève et fait le tour de la planète. Parasites radio, éclairs sur la face de nuit.",
        "weight": 0.7, "min_day": 2, "cooldown_hours": 30.0,
        "forecast_lead_hours": v2(2.0, 4.0), "duration_hours": v2(8.0, 16.0),
        "ramp_in_fraction": 0.4, "ramp_out_fraction": 0.3, "gustiness": 0.2,
        "effects": [("Storm", 1.0), ("Lightning", 0.6), ("Interference", 0.35), ("Dread", 0.2)],
        "strike_interval_seconds": v2(3.0, 10.0),
        "tint": color(1.0, 0.97, 0.9), "lightning_color": color(0.8, 0.88, 1.0),
        "site_latitude": v2(20.0, 60.0), "storm_size_degrees": 14.0, "band_wrap": 0.8, "band_width_degrees": 7.0,
    }),
    ("DA_Weather_LightningStorm", {
        "kind": "LightningStorm",
        "display_name": "Orage",
        "description": "Des éclairs éclatent sur la face sombre ; leurs flashs traversent les baies.",
        "weight": 1.5, "min_day": 1, "cooldown_hours": 8.0,
        "forecast_lead_hours": v2(0.5, 1.0), "duration_hours": v2(1.5, 3.0),
        "ramp_in_fraction": 0.2, "ramp_out_fraction": 0.3, "gustiness": 0.5,
        "effects": [("Storm", 0.6), ("Lightning", 1.0), ("Interference", 0.3), ("Dread", 0.3)],
        "strike_interval_seconds": v2(1.5, 6.0),
        "tint": color(0.92, 0.9, 0.86), "lightning_color": color(0.75, 0.85, 1.0),
        "site_latitude": v2(-50.0, 50.0), "storm_size_degrees": 10.0, "band_wrap": 0.1,
    }),
    ("DA_Weather_Eclipse", {
        "kind": "Eclipse",
        "display_name": "Passage dans l'ombre",
        "description": "Le vaisseau passe dans l'ombre de la planète : plus de soleil par les baies. Les créatures en profitent.",
        "weight": 1.0, "min_day": 1, "cooldown_hours": 18.0,
        "forecast_lead_hours": v2(0.5, 1.0), "duration_hours": v2(1.0, 2.0),
        "ramp_in_fraction": 0.1, "ramp_out_fraction": 0.1, "gustiness": 0.0,
        "effects": [("Darkness", 1.0), ("Agitation", 0.4), ("Dread", 0.5)],
    }),
    ("DA_Weather_RingDebris", {
        "kind": "RingDebris",
        "display_name": "Pluie de débris des anneaux",
        "description": "Le vaisseau traverse des débris des anneaux : impacts sur la coque, risque de brèche.",
        "weight": 0.8, "min_day": 3, "cooldown_hours": 24.0,
        "forecast_lead_hours": v2(1.0, 2.0), "duration_hours": v2(1.0, 2.0),
        "ramp_in_fraction": 0.25, "ramp_out_fraction": 0.25, "gustiness": 0.6,
        "effects": [("Debris", 1.0), ("Interference", 0.2), ("Dread", 0.4), ("Haze", 0.12)],
        "tint": color(0.9, 0.85, 0.75),
    }),
    ("DA_Weather_SolarFlare", {
        "kind": "SolarFlare",
        "display_name": "Éruption solaire",
        "description": "Le soleil s'embrase : lumière crue par les baies, électronique en panne par à-coups.",
        "weight": 0.6, "min_day": 2, "cooldown_hours": 24.0,
        "forecast_lead_hours": v2(0.2, 0.4), "duration_hours": v2(0.5, 1.0),
        "ramp_in_fraction": 0.05, "ramp_out_fraction": 0.5, "gustiness": 0.3,
        "effects": [("SunFlare", 1.0), ("Interference", 1.0), ("Aurora", 0.5), ("Dread", 0.3)],
        "glitch_interval_seconds": v2(3.0, 8.0),
        "aurora_color": color(1.0, 0.35, 0.55),
    }),
]


def build_events():
    cls = getattr(unreal, "PlanetWeatherEventDefinition", None)
    if cls is None:
        log("! PlanetWeatherEventDefinition missing (compile the PlanetWeather plugin first)")
        return
    for name, spec in EVENTS:
        asset = make_data_asset(name, cls)
        if not asset:
            continue
        props = dict(spec)
        props["kind"] = make_tag("PlanetWeather.Kind." + spec["kind"])
        props["effects"] = [effect(tag, amount) for tag, amount in spec["effects"]]
        set_props(asset, props)
        save(asset.get_path_name())
        log("+ %s" % name)


# --------------------------------------------------------------------------------------------
# 4. Rig in the open level
# --------------------------------------------------------------------------------------------

def place_rig():
    rig_cls = getattr(unreal, "PlanetWeatherRig", None)
    if rig_cls is None:
        log("! PlanetWeatherRig missing (compile the PlanetWeather plugin first)")
        return
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = sub.get_all_level_actors()
    if any(isinstance(a, rig_cls) for a in actors):
        log("= a Planet Weather Rig is already in the level")
        return
    planet = None
    sun = None
    shine = None
    for a in actors:
        if isinstance(a, unreal.StaticMeshActor):
            mesh = a.static_mesh_component.static_mesh
            if mesh and "saturn" in mesh.get_name().lower():
                planet = a
        elif isinstance(a, unreal.DirectionalLight):
            if a.get_actor_label() == "SaturnShine":
                shine = a
            elif sun is None:
                sun = a
    if planet is None:
        log("! no Saturn mesh in this level: open L_TestProcedural1 and run again")
        return
    if DRY:
        log("+ would place a rig on %s (sun %s, shine %s)" % (planet.get_actor_label(), sun and sun.get_actor_label(),
                                                              shine and shine.get_actor_label()))
        return
    rig = sub.spawn_actor_from_class(rig_cls, planet.get_actor_location())
    rig.set_actor_label("PlanetWeatherRig")
    set_props(rig, {"planet": planet, "sun": sun, "planet_shine": shine})
    preview = unreal.load_asset(DATA_DIR + "/DA_Weather_GreatWhiteStorm")
    if preview:
        set_props(rig, {"preview_event": preview})
    for light in (sun, shine):
        if light:
            comp = light.get_component_by_class(unreal.DirectionalLightComponent)
            if comp and comp.mobility != unreal.ComponentMobility.MOVABLE:
                light.modify()
                comp.set_mobility(unreal.ComponentMobility.MOVABLE)
                log("  %s set to Movable" % light.get_actor_label())
    rig.rerun_construction_scripts()
    log("+ Planet Weather Rig placed on %s (sun %s, shine %s): save the level" % (
        planet.get_actor_label(), sun.get_actor_label() if sun else "none", shine.get_actor_label() if shine else "none"))


build_shell_material()
build_parameter_collection()
build_incidents()
build_events()
if PLACE:
    place_rig()

unreal.log("[weather] ---- summary ----")
for line in report:
    unreal.log("[weather] " + line)
