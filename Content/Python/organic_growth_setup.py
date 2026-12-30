"""Unreal console: py organic_growth_setup.py [--dry]

Sets up the content of the organic growth (plugin OrganicGrowth and its bridges). Every step is
independent and never overwrites what exists. Summary in the Output Log (LogPython, prefix [growth]).
No level is touched.

Steps
 1. Player (BP_MillionnairePlayerBase): adds a Growth Torch component (hand torch, 20 s of fuel).
 2. Input: IA_GrowthTorch (key T, held) in /Game/30-Game_Settings/Input/Actions, mapped in IMC_Default,
    tagged Action.Growth.Torch (Started + Completed) in DA_InputMapping_Character.
 3. Incident DA_Incident_Growth in /Game/30-Game_Settings/Data/Incidents: the dashboard text of the
    damage the growth does (Config/DefaultGame.ini already points the ship bridge at it).
 4. Placeholder material M_Growth in /Game/10-Arts/Materials/Growth: wet dark flesh that swells
    with the scalar parameter "Growth" (the plugin sets it from 0 to 1).
 5. Blueprints in /Game/20-Blueprints/Growth: BP_GrowthObstruction, BP_GrowthHeart, BP_GrowthBreach,
    with engine shapes as placeholders (replace the meshes with real organic ones).

Then place them by hand: a BP_GrowthHeart in the ducts (Heart Id "Heart.Ducts", actor tag
Zone.Technical.Ducts), BP_GrowthObstruction in doorways of nearby zones, a BP_GrowthBreach on a
weak panel (Link Tags = the passage or shortcut behind it). Test with growth.list / growth.set.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
INPUT_ACTIONS = "/Game/30-Game_Settings/Input/Actions"
IMC_DEFAULT = "/Game/30-Game_Settings/Input/IMC_Default"
INPUT_MAPPING = "/Game/20-Blueprints/Context/Data/InputMapping/DA_InputMapping_Character"
TORCH_ACTION = "IA_GrowthTorch"
OLD_TORCH_KEY_ACTION = "/Game/30-Game_Settings/Input/Actions/IA_EquipFlashlight"
TORCH_KEY = "T"
INCIDENT_DIR = "/Game/30-Game_Settings/Data/Incidents"
INCIDENT_NAME = "DA_Incident_Growth"
MATERIAL_DIR = "/Game/10-Arts/Materials/Growth"
MATERIAL_NAME = "M_Growth"
BP_DIR = "/Game/20-Blueprints/Growth"

report = []
failures = []


def log(msg):
    unreal.log("[growth] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[growth] ! " + msg)
    failures.append(msg)


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def setp(obj, name, value):
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as exc:  # a renamed property must not stop the whole setup
        fail("cannot set %s.%s: %s" % (obj.get_class().get_name(), name, exc))
        return False


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built" % name)
    return None


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    try:
        text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
        if container.import_text(text):
            return container
    except Exception:
        pass
    fail("could not build tag container %s: set it by hand" % ", ".join(names))
    return unreal.GameplayTagContainer()


def find_component_template(handles, cls):
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj and obj.get_class().is_child_of(cls):
            return obj
    return None


# 1. Player ------------------------------------------------------------------------------------

def ensure_player():
    cls = getattr(unreal, "GrowthTorchComponent", None)
    if cls is None:
        fail("GrowthTorchComponent missing (plugin OrganicGrowth not compiled?)")
        return
    bp = unreal.load_asset(PLAYER_BP)
    if bp is None:
        fail("%s not found" % PLAYER_BP)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    if find_component_template(handles, cls.static_class()):
        log("player already has a Growth Torch, kept as is")
        return
    if DRY:
        log("would add a Growth Torch to the player")
        return
    params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
    handle, why = subsystem.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        fail("could not add the Growth Torch to the player: %s" % why)
        return
    subsystem.rename_subobject(handle, unreal.Text("GrowthTorch"))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(PLAYER_BP)
    log("player: Growth Torch added (20 s of fuel, key %s)" % TORCH_KEY)


# 2. Input -------------------------------------------------------------------------------------

def ensure_input():
    path = INPUT_ACTIONS + "/" + TORCH_ACTION
    if DRY:
        log("would set up %s (key %s) -> Action.Growth.Torch" % (path, TORCH_KEY))
        return
    action = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if action is None:
        action = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            TORCH_ACTION, INPUT_ACTIONS, unreal.InputAction, unreal.InputAction_Factory())
        if action is None:
            fail("could not create " + path)
            return
        setp(action, "value_type", unreal.InputActionValueType.BOOLEAN)
        save(path)
        log("created " + path)

    imc = unreal.load_asset(IMC_DEFAULT)
    if imc is None:
        fail("missing %s: map %s to a key by hand" % (IMC_DEFAULT, TORCH_ACTION))
    else:
        mapped = any(m.get_editor_property("action") == action for m in imc.get_editor_property("mappings"))
        if mapped:
            log("%s already mapped in IMC_Default" % TORCH_ACTION)
        else:
            # An action of the first prototype that nothing listens to any more was on the same key.
            old = unreal.load_asset(OLD_TORCH_KEY_ACTION)
            if old is not None and any(m.get_editor_property("action") == old for m in imc.get_editor_property("mappings")):
                imc.unmap_all_keys_from_action(old)
                log("IMC_Default: IA_EquipFlashlight no longer on %s (nothing used it)" % TORCH_KEY)
            key = unreal.Key()
            key.set_editor_property("key_name", TORCH_KEY)
            imc.map_key(action, key)
            save(IMC_DEFAULT)
            log("IMC_Default: %s on %s (check it does not clash with another action)" % (TORCH_ACTION, TORCH_KEY))

    da = unreal.load_asset(INPUT_MAPPING)
    torch_tag = tag("Action.Growth.Torch")
    if da is None or torch_tag is None:
        fail("missing %s or tag Action.Growth.Torch: map it by hand" % INPUT_MAPPING)
        return
    try:
        da.set_tag_mapping(action, torch_tag, [unreal.TriggerEvent.STARTED, unreal.TriggerEvent.COMPLETED])
        save(INPUT_MAPPING)
        log("DA_InputMapping_Character: %s -> Action.Growth.Torch (Started, Completed)" % TORCH_ACTION)
    except Exception as exc:
        fail("could not map %s in %s: %s" % (TORCH_ACTION, INPUT_MAPPING, exc))


# 3. Incident ----------------------------------------------------------------------------------

def ensure_incident():
    path = INCIDENT_DIR + "/" + INCIDENT_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s exists, kept as is" % INCIDENT_NAME)
        return
    if DRY:
        log("would create " + path)
        return
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.IncidentDefinition)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(INCIDENT_NAME, INCIDENT_DIR, unreal.IncidentDefinition, factory)
    if asset is None:
        fail("could not create " + path)
        return
    growth_tag = tag("Incident.Growth")
    if growth_tag:
        asset.set_editor_property("incident_tag", growth_tag)
    setp(asset, "title", game_text.text("Végétation dans les installations"))
    setp(asset, "description", game_text.text("La chose qui pousse dans le vaisseau a pris la zone : racines dans les "
                                           "gaines, éclairage qui étouffe, portes qui ne ferment plus."))
    setp(asset, "resolution_hint", game_text.text("Réparer sur place pour quelques heures, ou brûler la croissance "
                                               "et tuer son cœur pour de bon."))
    setp(asset, "initial_severity", unreal.ShipIncidentSeverity.MINOR)
    save(path)
    log("created %s (title, description, hint; severity and systems come from the bridge)" % INCIDENT_NAME)


# 4. Material ----------------------------------------------------------------------------------

def ensure_material():
    path = MATERIAL_DIR + "/" + MATERIAL_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s exists, kept as is" % MATERIAL_NAME)
        return unreal.load_asset(path)
    if DRY:
        log("would create " + path)
        return None
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        MATERIAL_NAME, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        fail("could not create " + path)
        return None
    lib = unreal.MaterialEditingLibrary
    growth = lib.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -700, 0)
    setp(growth, "parameter_name", "Growth")
    setp(growth, "default_value", 1.0)
    dry_color = lib.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -700, -250)
    setp(dry_color, "parameter_name", "SeedlingColor")
    setp(dry_color, "default_value", unreal.LinearColor(0.05, 0.035, 0.03, 1.0))
    wet_color = lib.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -700, -450)
    setp(wet_color, "parameter_name", "GrownColor")
    setp(wet_color, "default_value", unreal.LinearColor(0.22, 0.035, 0.04, 1.0))
    lerp = lib.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, -350, -300)
    lib.connect_material_expressions(dry_color, "", lerp, "A")
    lib.connect_material_expressions(wet_color, "", lerp, "B")
    lib.connect_material_expressions(growth, "", lerp, "Alpha")
    lib.connect_material_property(lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)
    # Wet when grown: roughness 0.7 -> 0.25.
    rough = lib.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, -350, 0)
    setp(rough, "const_a", 0.7)
    setp(rough, "const_b", 0.25)
    lib.connect_material_expressions(growth, "", rough, "Alpha")
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(material)
    save(path)
    log("created %s (placeholder: Growth 0..1 darkens -> wet red flesh)" % path)
    return material


# 5. Blueprints --------------------------------------------------------------------------------

def make_blueprint(name, parent):
    path = BP_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s exists, kept as is" % name)
        return None
    if parent is None:
        fail("%s: parent class missing (plugin OrganicGrowth not compiled?)" % name)
        return None
    if DRY:
        log("would create " + path)
        return None
    factory = unreal.BlueprintFactory()
    setp(factory, "parent_class", parent)
    bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, BP_DIR, unreal.Blueprint, factory)
    if bp is None:
        fail("could not create " + path)
    return bp


def set_mesh(cdo, component_name, mesh_path, material, scale=None, location=None):
    try:
        comp = cdo.get_editor_property(component_name)
    except Exception as exc:
        fail("%s: no component %s (%s)" % (cdo.get_class().get_name(), component_name, exc))
        return
    mesh = unreal.load_asset(mesh_path)
    if mesh:
        setp(comp, "static_mesh", mesh)
    if material:
        try:
            comp.set_material(0, material)
        except Exception as exc:
            fail("%s.%s: material: %s" % (cdo.get_class().get_name(), component_name, exc))
    if scale:
        setp(comp, "relative_scale3d", unreal.Vector(*scale))
    if location:
        setp(comp, "relative_location", unreal.Vector(*location))


def ensure_blueprints(material):
    obstruction = make_blueprint("BP_GrowthObstruction", getattr(unreal, "GrowthObstruction", None))
    if obstruction:
        unreal.BlueprintEditorLibrary.compile_blueprint(obstruction)
        cdo = unreal.get_default_object(obstruction.generated_class())
        # A swollen membrane across a 2 m x 2.2 m doorway.
        set_mesh(cdo, "growth_mesh", "/Engine/BasicShapes/Sphere", material, (0.35, 2.0, 2.2), (0, 0, 110))
        unreal.BlueprintEditorLibrary.compile_blueprint(obstruction)
        save(BP_DIR + "/BP_GrowthObstruction")
        log("created BP_GrowthObstruction (placeholder membrane)")

    heart = make_blueprint("BP_GrowthHeart", getattr(unreal, "GrowthHeart", None))
    if heart:
        unreal.BlueprintEditorLibrary.compile_blueprint(heart)
        cdo = unreal.get_default_object(heart.generated_class())
        set_mesh(cdo, "heart_mesh", "/Engine/BasicShapes/Sphere", material, (1.4, 1.4, 1.1), (0, 0, 70))
        unreal.BlueprintEditorLibrary.compile_blueprint(heart)
        save(BP_DIR + "/BP_GrowthHeart")
        log("created BP_GrowthHeart (placeholder sphere; set Heart Id when placing)")

    breach = make_blueprint("BP_GrowthBreach", getattr(unreal, "GrowthBreach", None))
    if breach:
        unreal.BlueprintEditorLibrary.compile_blueprint(breach)
        cdo = unreal.get_default_object(breach.generated_class())
        set_mesh(cdo, "panel", "/Engine/BasicShapes/Cube", None, (0.05, 1.2, 1.2), (0, 0, 60))
        set_mesh(cdo, "growth_rim", "/Engine/BasicShapes/Cylinder", material, (0.15, 1.4, 1.4), (6, 0, 60))
        unreal.BlueprintEditorLibrary.compile_blueprint(breach)
        save(BP_DIR + "/BP_GrowthBreach")
        log("created BP_GrowthBreach (placeholder panel and rim; set Link Tags when placing)")


def main():
    for step in (ensure_player, ensure_input, ensure_incident):
        try:
            step()
        except Exception as exc:
            fail("step %s failed: %s" % (step.__name__, exc))
    material = None
    try:
        material = ensure_material()
    except Exception as exc:
        fail("material failed: %s" % exc)
    try:
        ensure_blueprints(material)
    except Exception as exc:
        fail("blueprints failed: %s" % exc)

    unreal.log("[growth] ---- summary ----")
    for line in report:
        unreal.log("[growth] " + line)
    for line in failures:
        unreal.log_warning("[growth] ! " + line)
    unreal.log("[growth] done, %d problem(s)%s" % (len(failures), " (dry run)" if DRY else ""))


main()
