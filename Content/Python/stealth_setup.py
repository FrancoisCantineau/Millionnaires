"""Unreal console: py stealth_setup.py [--dry]

Input of the Stealth plugin and of the dimmed, hand-cranked flashlight. Never overwrites what exists
(an existing action or key is kept as is). Summary in the Output Log (category LogPython).

Creates in /Game/30-Game_Settings/Input/Actions, maps in IMC_Default (keys of a French keyboard) and in
DA_InputMapping_Character:
  IA_HoldBreath       A, held   Action.Breath
  IA_Throw            C         Action.Throw
  IA_DimFlashlight    W         Action.Flashlight.Dim
  IA_CrankFlashlight  B, held   Action.Flashlight.Crank

No component to add: the Stealth component comes by itself. Nothing is placed in levels: hiding spots,
things to throw and noisy floors are placed by hand (Docs/Discretion/README.md).
"""
import sys

import unreal

DRY = "--dry" in sys.argv

INPUT_ACTIONS = "/Game/30-Game_Settings/Input/Actions"
IMC_DEFAULT = "/Game/30-Game_Settings/Input/IMC_Default"
INPUT_MAPPING = "/Game/20-Blueprints/Context/Data/InputMapping/DA_InputMapping_Character"

# (action, value type, tag, keys, events)
INPUTS = [
    ("IA_HoldBreath", "BOOLEAN", "Action.Breath", ["A"], ["STARTED", "COMPLETED"]),
    ("IA_Throw", "BOOLEAN", "Action.Throw", ["C"], ["STARTED"]),
    ("IA_DimFlashlight", "BOOLEAN", "Action.Flashlight.Dim", ["W"], ["STARTED"]),
    ("IA_CrankFlashlight", "BOOLEAN", "Action.Flashlight.Crank", ["B"], ["STARTED", "COMPLETED"]),
]

report = []


def log(msg):
    unreal.log("[stealth] " + msg)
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


run_step("inputs", ensure_inputs)

unreal.log("[stealth] ---- summary ----")
for line in report:
    unreal.log("[stealth] " + line)
