"""Unreal console: py apply_retouches.py [--dry]

Applies the Blueprint / asset retouches that follow the code refactor of December 2026
(see retouches-blueprint.md). Every step is independent: a step that fails is reported and the
others still run. Run it once after compiling, then check the summary in the Output Log
(category LogPython). Nothing is deleted.

Steps
 1. Player Blueprint: adds Interaction, Traversal, Flashlight and Speed Profile components.
 2. DA_PlayerSpeed (MovementSpeedConfig): walk 400, run 650.
 3. Item definitions DA_Item_Medkit / DA_Item_Ration / DA_Item_Battery with a Consumable fragment.
 4. DA_InputMapping_Character: Run -> Action.Sprint, ToggleFlashlight -> Action.Flashlight.Toggle,
    Crouch -> Action.Crouch, UseHealth / UseFood / UseBattery -> Action.Use.* (with the events each needs).
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
PROMPT_WIDGET = "/Game/50-UI/FPS/WBP_InteractionPrompt"
SPEED_DIR = "/Game/30-Game_Settings/Data/Player"
SPEED_ASSET = "DA_PlayerSpeed"
ITEM_DIR = "/Game/30-Game_Settings/Data/Item"
INPUT_MAPPING = "/Game/20-Blueprints/Context/Data/InputMapping/DA_InputMapping_Character"
INPUT_ACTIONS = "/Game/30-Game_Settings/Input/Actions"

report = []


def log(msg):
    unreal.log("[retouches] " + msg)
    report.append(msg)


def make_tag(name):
    """FGameplayTag from its name. Returns None if the tag does not exist or cannot be built."""
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return None


def save(path):
    if DRY:
        return
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


# --------------------------------------------------------------------------------------------
# 2. Speed config (before the player, which references it)
# --------------------------------------------------------------------------------------------
def ensure_speed_config():
    path = SPEED_DIR + "/" + SPEED_ASSET
    asset = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if asset is None:
        if DRY:
            log("would create " + path)
            return None
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.MovementSpeedConfig)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            SPEED_ASSET, SPEED_DIR, unreal.MovementSpeedConfig, factory)
        log("created " + path)
    walk = make_tag("Movement.Profile.Walk")
    run = make_tag("Movement.Profile.Run")
    if walk and run:
        asset.set_editor_property("speed_profiles", {walk: 400.0, run: 650.0})
        log("  speed profiles: Walk 400, Run 650")
    save(path)
    return asset


# --------------------------------------------------------------------------------------------
# 1. Player components
# --------------------------------------------------------------------------------------------
def existing_component_classes(subsystem, handles):
    classes = set()
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj:
            classes.add(obj.get_class().get_name())
    return classes


def add_component(subsystem, bp, root, cls, name):
    params = unreal.AddNewSubobjectParams(parent_handle=root, new_class=cls, blueprint_context=bp)
    handle, fail = subsystem.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        log("  ! could not add %s: %s" % (name, fail))
        return None
    subsystem.rename_subobject(handle, unreal.Text(name))
    data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
    log("  added component " + name)
    return unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)


def retouch_player(speed_config):
    bp = unreal.load_asset(PLAYER_BP)
    if bp is None:
        log("! player Blueprint not found: " + PLAYER_BP)
        return
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    root = handles[0]
    present = existing_component_classes(subsystem, handles)
    log("player components already there: " + ", ".join(sorted(present)))

    wanted = [
        (unreal.InteractionComponent, "Interaction"),
        (unreal.TraversalComponent, "Traversal"),
        (unreal.FlashlightEquipmentComponent, "Flashlight"),
        (unreal.SpeedProfileComponent, "SpeedProfile"),
        (getattr(unreal, "HungerComponent", None), "Hunger"),
        (getattr(unreal, "CameraFeelComponent", None), "CameraFeel"),
        (getattr(unreal, "UpgradeReceiverComponent", None), "UpgradeReceiver"),
        (getattr(unreal, "OnboardingPlayerComponent", None), "Onboarding"),
    ]
    for cls, name in wanted:
        if cls is None:
            log("  ! %s: plugin disabled, skipped" % name)
            continue
        if cls.static_class().get_name() in present:
            log("  %s already present, kept as is" % name)
            continue
        if DRY:
            log("  would add " + name)
            continue
        comp = add_component(subsystem, bp, root, cls, name)
        if comp is None:
            continue
        if cls is unreal.InteractionComponent:
            widget = unreal.EditorAssetLibrary.load_blueprint_class(PROMPT_WIDGET)
            if widget:
                comp.set_editor_property("prompt_widget_class", widget)
                log("    prompt widget = WBP_InteractionPrompt")
        if cls is unreal.SpeedProfileComponent and speed_config:
            comp.set_editor_property("speed_config", speed_config)
            walk = make_tag("Movement.Profile.Walk")
            run = make_tag("Movement.Profile.Run")
            if walk and run:
                comp.set_editor_property("default_profile", walk)
                comp.set_editor_property("sprint_profile", run)
            comp.set_editor_property("speed_change_time", 0.2)
            log("    speed config = DA_PlayerSpeed, walk / run, 0.2 s")

    if not DRY:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        save(PLAYER_BP)
        log("player Blueprint compiled and saved (check its compiler results)")


# --------------------------------------------------------------------------------------------
# 3. Item definitions
# --------------------------------------------------------------------------------------------
ITEMS = [
    ("DA_Item_Medkit", "Trousse de soin", "Soigne une partie de la vie.", "DA_Health", 3),
    ("DA_Item_Ration", "Ration", "Calme la faim.", "DA_Food", 5),
    ("DA_Item_Battery", "Pile", "Recharge la lampe torche.", "DA_Battery", 4),
]


def ensure_items():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for asset_name, display, desc, config_name, stack in ITEMS:
        path = ITEM_DIR + "/" + asset_name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            log("  %s already exists, kept as is" % asset_name)
            continue
        if DRY:
            log("  would create " + path)
            continue
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.ItemDefinition)
        item = tools.create_asset(asset_name, ITEM_DIR, unreal.ItemDefinition, factory)
        item.set_editor_property("display_name", game_text.text(display))
        item.set_editor_property("description", game_text.text(desc))
        item.set_editor_property("stacking_type", unreal.ItemStackingType.STACKABLE)
        item.set_editor_property("max_stack_size", stack)
        config = unreal.load_asset(ITEM_DIR + "/" + config_name)
        if config:
            fragment = unreal.new_object(unreal.ConsumableItemFragment, outer=item)
            fragment.set_editor_property("config", config)
            item.set_editor_property("fragments", [fragment])
        else:
            log("  ! %s not found, %s has no effect yet" % (config_name, asset_name))
        save(path)
        log("  created %s (%s, consumable %s)" % (asset_name, display, config_name))


# --------------------------------------------------------------------------------------------
# 4. Input mapping
# --------------------------------------------------------------------------------------------
INPUTS = [
    ("IA_Run", "Action.Sprint", [unreal.TriggerEvent.STARTED, unreal.TriggerEvent.COMPLETED]),
    ("IA_ToggleFlashlight", "Action.Flashlight.Toggle", [unreal.TriggerEvent.STARTED]),
    ("IA_Crouch", "Action.Crouch", [unreal.TriggerEvent.STARTED, unreal.TriggerEvent.COMPLETED]),
    ("IA_UseHealth", "Action.Use.Health", [unreal.TriggerEvent.STARTED]),
    ("IA_UseFood", "Action.Use.Food", [unreal.TriggerEvent.STARTED]),
    ("IA_UseBattery", "Action.Use.Battery", [unreal.TriggerEvent.STARTED]),
    ("IA_Inventory", "Action.Inventory.Open", [unreal.TriggerEvent.STARTED]),
]


def retouch_input_mapping():
    asset = unreal.load_asset(INPUT_MAPPING)
    if asset is None:
        log("! input mapping not found: " + INPUT_MAPPING)
        return
    mappings = list(asset.get_editor_property("mappings"))
    changed = False
    for action_name, tag_name, events in INPUTS:
        action = unreal.load_asset(INPUT_ACTIONS + "/" + action_name)
        tag = make_tag(tag_name)
        if action is None or tag is None:
            log("  ! skipped %s -> %s" % (action_name, tag_name))
            continue
        entry = next((m for m in mappings if m.get_editor_property("action") == action), None)
        if entry is not None and str(entry.get_editor_property("tag").get_editor_property("tag_name")) == tag_name:
            log("  %s already mapped to %s" % (action_name, tag_name))
            continue
        if DRY:
            log("  would map %s -> %s" % (action_name, tag_name))
            continue
        if entry is None:
            entry = unreal.InputTagMapping()
            mappings.append(entry)
        entry.set_editor_property("action", action)
        entry.set_editor_property("tag", tag)
        entry.set_editor_property("events", events)
        changed = True
        log("  mapped %s -> %s" % (action_name, tag_name))
    if changed:
        asset.set_editor_property("mappings", mappings)
        save(INPUT_MAPPING)


def run_step(name, fn, *args):
    log("== " + name)
    try:
        return fn(*args)
    except Exception as error:  # keep going, report at the end
        log("! step failed: %s" % error)
        return None


speed = run_step("speed config", ensure_speed_config)
run_step("player components", retouch_player, speed)
run_step("item definitions", ensure_items)
run_step("input mapping", retouch_input_mapping)

unreal.log("[retouches] ---- summary ----")
for line in report:
    unreal.log("[retouches] " + line)
