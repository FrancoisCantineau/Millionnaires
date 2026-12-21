"""Unreal console: py traversal_moves_setup.py [--dry]

Sets up the content that goes with the TraversalMoves plugin. Every step is independent and never
overwrites what exists (an existing component, action or key is kept as is). Summary in the
Output Log (category LogPython).

Steps
 1. Player (BP_MillionnairePlayerBase): adds a Traversal Moves component ("TraversalMoves").
 2. Input: creates IA_Prone (bool) in /Game/30-Game_Settings/Input/Actions, maps it to the X key in
    IMC_Default, and to the tag Action.Prone (Started) in DA_InputMapping_Character.
    Jump, Crouch, Sprint and Move are already mapped (Crouch and Sprint need Started + Completed,
    done by apply_retouches.py).

Nothing is placed in levels: put Traversal Ladder Volumes on the ladders (Place Actors, search
"Traversal Ladder"), the rungs on the back face of the box, the arrow toward the climber, the
ladder mesh in Pass Through Actors. Traversal Rule Volumes forbid moves where they would break a
sequence. Mantle, vault, hang, slide and prone need nothing placed.
"""
import sys

import unreal

DRY = "--dry" in sys.argv

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
INPUT_ACTIONS = "/Game/30-Game_Settings/Input/Actions"
IMC_DEFAULT = "/Game/30-Game_Settings/Input/IMC_Default"
INPUT_MAPPING = "/Game/20-Blueprints/Context/Data/InputMapping/DA_InputMapping_Character"

# (action, value type, tag, keys, events)
INPUTS = [
    ("IA_Prone", "BOOLEAN", "Action.Prone", ["X"], ["STARTED"]),
]

report = []


def log(msg):
    unreal.log("[traversal] " + msg)
    report.append(msg)


def save(asset_or_path):
    if DRY:
        return
    path = asset_or_path if isinstance(asset_or_path, str) else asset_or_path.get_path_name().split(".")[0]
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return None


def make_key(name):
    key = unreal.Key()
    key.set_editor_property("key_name", name)
    return key


def find_component_template(handles, cls):
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj and obj.get_class().is_child_of(cls):
            return obj
    return None


def ensure_player_component():
    log("Player component")
    cls = getattr(unreal, "TraversalMovesComponent", None)
    if cls is None:
        log("! TraversalMovesComponent missing (plugin TraversalMoves not compiled?)")
        return
    bp = unreal.load_asset(PLAYER_BP)
    if bp is None:
        log("! %s not found" % PLAYER_BP)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    if find_component_template(handles, cls.static_class()):
        log("  Traversal Moves already on the player, kept as is")
        return
    if DRY:
        log("  would add Traversal Moves to the player")
        return
    params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
    handle, fail = subsystem.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        log("! could not add the component: %s" % fail)
        return
    subsystem.rename_subobject(handle, unreal.Text("TraversalMoves"))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(PLAYER_BP)
    log("  Traversal Moves added to the player")


def ensure_inputs():
    log("Input")
    imc = unreal.load_asset(IMC_DEFAULT)
    da = unreal.load_asset(INPUT_MAPPING)
    if imc is None:
        log("! missing %s: map the keys by hand" % IMC_DEFAULT)
    if da is None:
        log("! missing %s: map the tags by hand" % INPUT_MAPPING)
    tools = unreal.AssetToolsHelpers.get_asset_tools()

    existing_keys = set()
    if imc:
        for mapping in imc.get_editor_property("mappings"):
            action = mapping.get_editor_property("action")
            existing_keys.add((action.get_name() if action else "", str(mapping.get_editor_property("key").get_editor_property("key_name"))))

    for (name, value_type, tag_name, keys, events) in INPUTS:
        path = "%s/%s" % (INPUT_ACTIONS, name)
        if DRY:
            log("  would set up %s -> %s (%s)" % (name, tag_name, ", ".join(keys)))
            continue
        action = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
        if action is None:
            try:
                action = tools.create_asset(name, INPUT_ACTIONS, unreal.InputAction, unreal.InputAction_Factory())
                action.set_editor_property("value_type", getattr(unreal.InputActionValueType, value_type))
                save(action)
                log("  created %s" % path)
            except Exception as exc:
                log("! could not create %s: %s" % (path, exc))
                continue
        if imc:
            for key in keys:
                if (name, key) in existing_keys:
                    log("  %s already on %s" % (name, key))
                    continue
                try:
                    imc.map_key(action, make_key(key))
                    log("  %s mapped on %s in IMC_Default" % (name, key))
                except Exception as exc:
                    log("! could not map %s on %s: %s" % (key, name, exc))
        tag = make_tag(tag_name)
        if da and tag:
            try:
                da.set_tag_mapping(action, tag, [getattr(unreal.TriggerEvent, e) for e in events])
                log("  %s -> %s in DA_InputMapping_Character" % (name, tag_name))
            except Exception as exc:
                log("! could not add %s to DA_InputMapping_Character: %s" % (tag_name, exc))
    if imc and not DRY:
        save(IMC_DEFAULT)
    if da and not DRY:
        save(INPUT_MAPPING)


def run_step(name, fn):
    try:
        fn()
    except Exception as error:  # keep going, report at the end
        log("! step %s failed: %s" % (name, error))


run_step("player", ensure_player_component)
run_step("inputs", ensure_inputs)

unreal.log("[traversal] ---- summary ----")
for line in report:
    unreal.log("[traversal] " + line)
