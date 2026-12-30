"""Unreal console: py remote_operation_setup.py [--dry]

Sets up the content of the remote operation feature (plugins RemoteOperation, RemoteDrones and their
bridges). Every step is independent and never overwrites what exists. Summary in the Output Log
(category LogPython, prefix [remote]).

Steps
 1. Player (BP_MillionnairePlayerBase): adds a Remote Operator component (drives machines), with the keys of IA_Move.
 2. Item DA_Item_RemoteController in /Game/30-Game_Settings/Data/Item: the controller ("manette de
    telepilotage"), category Item.Tool.RemoteController. Put it in a locker or the control room.
 3. Material M_RemoteScreen in /Game/10-Arts/Materials/RemoteOperation: unlit, texture parameter
    "Feed" on emissive (what the terminal screens show).
 4. Blueprints in /Game/20-Blueprints/RemoteOperation, with French names:
    BP_RemoteTerminal (screen material set), BP_SpiderDrone, BP_RemoteCart.

Nothing is placed in levels: drop a BP_RemoteTerminal and a BP_SpiderDrone (where it docks), then
in the terminal's Port > Machines pick the drone (or leave empty: every machine in range).
Testing without the item: console remote.IgnoreController 1. Debug link: remote.link.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
IMC_DEFAULT = "/Game/30-Game_Settings/Input/IMC_Default"
WALK_ACTION = "/Game/30-Game_Settings/Input/Actions/IA_Move"
ITEM_DIR = "/Game/30-Game_Settings/Data/Item"
ITEM_NAME = "DA_Item_RemoteController"
MATERIAL_DIR = "/Game/10-Arts/Materials/RemoteOperation"
MATERIAL_NAME = "M_RemoteScreen"
BP_DIR = "/Game/20-Blueprints/RemoteOperation"

report = []
failures = []


def log(msg):
    unreal.log("[remote] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[remote] ! " + msg)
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
    cls = getattr(unreal, "RemoteOperatorComponent", None)
    if cls is None:
        fail("RemoteOperatorComponent missing (plugin RemoteOperation not compiled?)")
        return
    bp = unreal.load_asset(PLAYER_BP)
    if bp is None:
        fail("%s not found" % PLAYER_BP)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    template = find_component_template(handles, cls.static_class())
    if template:
        log("player already has a Remote Operator")
        if DRY:
            log("would give it the walking keys")
        elif follow_walking_keys(template):
            unreal.BlueprintEditorLibrary.compile_blueprint(bp)
            save(PLAYER_BP)
        return
    if DRY:
        log("would add a Remote Operator to the player")
        return
    params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
    handle, why = subsystem.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        fail("could not add the Remote Operator to the player: %s" % why)
        return
    subsystem.rename_subobject(handle, unreal.Text("RemoteOperator"))
    template = find_component_template([handle], cls.static_class())
    if template:
        follow_walking_keys(template)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(PLAYER_BP)
    log("player: Remote Operator added")


def follow_walking_keys(component):
    """The machines are driven with the keys the player walks with (Z Q S D on a French keyboard)."""
    if component.get_editor_property("walk_mapping") and component.get_editor_property("walk_action"):
        return False
    mapping = unreal.load_asset(IMC_DEFAULT)
    action = unreal.load_asset(WALK_ACTION)
    if mapping is None or action is None:
        fail("missing %s or %s: set Walk Mapping and Walk Action of the Remote Operator by hand" % (IMC_DEFAULT, WALK_ACTION))
        return False
    setp(component, "walk_mapping", mapping)
    setp(component, "walk_action", action)
    log("Remote Operator: driven with the walking keys")
    return True


# 2. Controller item ---------------------------------------------------------------------------

def ensure_item():
    path = ITEM_DIR + "/" + ITEM_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s exists, kept as is" % ITEM_NAME)
        return
    if DRY:
        log("would create " + path)
        return
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", unreal.ItemDefinition)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ITEM_NAME, ITEM_DIR, unreal.ItemDefinition, factory)
    if asset is None:
        fail("could not create " + path)
        return
    setp(asset, "DisplayName", game_text.text("Manette de télépilotage"))
    setp(asset, "Description", game_text.text("Petite manette à câble. Se branche sur un poste ou une prise pour piloter un drone ou un engin."))
    setp(asset, "Categories", tag_container("Item.Tool.RemoteController"))
    save(path)
    log("created " + path)


# 3. Screen material ---------------------------------------------------------------------------

def ensure_material():
    path = MATERIAL_DIR + "/" + MATERIAL_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s exists, kept as is" % MATERIAL_NAME)
        return unreal.load_asset(path)
    if DRY:
        log("would create " + path)
        return None
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(MATERIAL_NAME, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        fail("could not create " + path)
        return None
    lib = unreal.MaterialEditingLibrary
    setp(material, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    feed = lib.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
    setp(feed, "parameter_name", "Feed")
    black = unreal.load_asset("/Engine/EngineResources/Black")
    if black:
        setp(feed, "texture", black)
    gain = lib.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 250)
    setp(gain, "parameter_name", "Brightness")
    setp(gain, "default_value", 1.6)
    mult = lib.create_material_expression(material, unreal.MaterialExpressionMultiply, -200, 100)
    lib.connect_material_expressions(feed, "RGB", mult, "A")
    lib.connect_material_expressions(gain, "", mult, "B")
    lib.connect_material_property(mult, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(material)
    save(path)
    log("created %s (texture parameter Feed on emissive, Brightness 1.6)" % path)
    return material


# 4. Blueprints --------------------------------------------------------------------------------

def make_blueprint(name, parent):
    path = BP_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s exists, kept as is" % name)
        return None
    if parent is None:
        fail("%s: parent class missing (plugin not compiled?)" % name)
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


def set_operable_name(bp, text):
    cdo = unreal.get_default_object(bp.generated_class())
    try:
        operable = cdo.get_editor_property("operable")
        setp(operable, "display_name", game_text.text(text))
    except Exception as exc:
        fail("%s: could not name the machine: %s" % (bp.get_name(), exc))


def ensure_blueprints(material):
    terminal = make_blueprint("BP_RemoteTerminal", getattr(unreal, "RemoteTerminal", None))
    if terminal:
        unreal.BlueprintEditorLibrary.compile_blueprint(terminal)
        cdo = unreal.get_default_object(terminal.generated_class())
        if material:
            setp(cdo, "screen_material", material)
        setp(cdo, "terminal_name", game_text.text("poste de télépilotage"))
        unreal.BlueprintEditorLibrary.compile_blueprint(terminal)
        save(BP_DIR + "/BP_RemoteTerminal")
        log("created BP_RemoteTerminal")

    for name, cls_name, label in (("BP_SpiderDrone", "SpiderDrone", "Drone araignée"),
                                  ("BP_RemoteCart", "RemoteCart", "Voiturette")):
        bp = make_blueprint(name, getattr(unreal, cls_name, None))
        if bp:
            unreal.BlueprintEditorLibrary.compile_blueprint(bp)
            set_operable_name(bp, label)
            unreal.BlueprintEditorLibrary.compile_blueprint(bp)
            save(BP_DIR + "/" + name)
            log("created %s (%s)" % (name, label))


def main():
    material = None
    for step in (ensure_player, ensure_item):
        try:
            step()
        except Exception as exc:
            fail("step %s failed: %s" % (step.__name__, exc))
    try:
        material = ensure_material()
    except Exception as exc:
        fail("material failed: %s" % exc)
    try:
        ensure_blueprints(material)
    except Exception as exc:
        fail("blueprints failed: %s" % exc)

    unreal.log("[remote] ---- summary ----")
    for line in report:
        unreal.log("[remote] " + line)
    for line in failures:
        unreal.log_warning("[remote] ! " + line)
    unreal.log("[remote] done, %d problem(s)" % len(failures))


main()
