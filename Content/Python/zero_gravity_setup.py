"""Unreal console: py zero_gravity_setup.py [--dry]

Sets up the content that goes with the ZeroGravity plugin and its bridges. Every step is
independent and never overwrites what exists (an existing component or asset is kept as is).
Summary in the Output Log (category LogPython).

Steps
 1. Player (BP_MillionnairePlayerBase): adds a Zero Gravity Movement component (response Float).
 2. Creature Blueprints made by creature_setup.py (BP_Creature_*): adds a Zero Gravity Movement
    component. Le Rodeur (Stalker) and La Chose (Signature) cling, the others float.
 3. Archetype DA_Creature_Stalker: adds the Zero-G Lunge behaviour (leaps across the room).
 4. Incident DA_Incident_GravityFailure in /Game/30-Game_Settings/Data/Incidents:
    "Gravite instable" (Minor = unstable) that becomes "Gravite coupee" (Major) after 4 game minutes.

Nothing is placed in levels: put Zero Gravity Volumes (Place Actors, search "Zero Gravity") around
the rooms, set their Area Tag to the zone tag (Zone.Quarter.Deck2...), and a Gravity Generator Panel
with the same zone where the player has to go and repair it.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"
CREATURE_DIR = "/Game/20-Blueprints/Ennemy/Creatures"
INCIDENT_DIR = "/Game/30-Game_Settings/Data/Incidents"
INCIDENT_NAME = "DA_Incident_GravityFailure"

# Creature Blueprint -> Zero Gravity response.
CREATURES = {
    "BP_Creature_Lightbound": "FLOAT",
    "BP_Creature_Stalker": "CLING",
    "BP_Creature_Listener": "FLOAT",
    "BP_Creature_Mimic": "FLOAT",
    "BP_Creature_Signature": "CLING",
}

report = []


def log(msg):
    unreal.log("[zero-g] " + msg)
    report.append(msg)


def save(path):
    if not DRY:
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


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    try:
        text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
        if container.import_text(text):
            return container
    except Exception:
        pass
    log("  ! could not build tag container %s: set it by hand" % ", ".join(names))
    return unreal.GameplayTagContainer()


def set_props(obj, props):
    for key, value in props.items():
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            log("  ! %s.%s: %s" % (obj.get_class().get_name(), key, exc))


def find_component_template(handles, cls):
    for handle in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
        if obj and obj.get_class().is_child_of(cls):
            return obj
    return None


def ensure_component(bp_path, response_name):
    """Adds a Zero Gravity Movement component to a character Blueprint. True if added."""
    cls = getattr(unreal, "ZeroGravityMovementComponent", None)
    if cls is None:
        log("! ZeroGravityMovementComponent missing (plugin not compiled?)")
        return False
    bp = unreal.load_asset(bp_path)
    if bp is None:
        log("! %s not found, skipped" % bp_path)
        return False
    name = bp_path.rsplit("/", 1)[-1]
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_blueprint(bp)
    if find_component_template(handles, cls.static_class()):
        log("%s already has a Zero Gravity Movement, kept as is" % name)
        return False
    if DRY:
        log("would add a Zero Gravity Movement (%s) to %s" % (response_name, name))
        return False
    params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls, blueprint_context=bp)
    handle, fail = subsystem.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
        log("! %s: could not add the component: %s" % (name, fail))
        return False
    subsystem.rename_subobject(handle, unreal.Text("ZeroGravity"))
    data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
    comp = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(data)
    response = getattr(unreal.ZeroGravityResponse, response_name, None)
    if comp is not None and response is not None:
        set_props(comp, {"response": response})
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(bp_path)
    log("%s: Zero Gravity Movement added (%s)" % (name, response_name.lower()))
    return True


def ensure_player():
    ensure_component(PLAYER_BP, "FLOAT")


def ensure_creatures():
    for bp_name, response in CREATURES.items():
        path = CREATURE_DIR + "/" + bp_name
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            log("! %s not found (run creature_setup.py first), skipped" % bp_name)
            continue
        ensure_component(path, response)


def ensure_stalker_lunge():
    path = CREATURE_DIR + "/DA_Creature_Stalker"
    archetype = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    cls = getattr(unreal, "CreatureBehavior_ZeroGravityLunge", None)
    if archetype is None or cls is None:
        log("! DA_Creature_Stalker or the Zero-G Lunge behaviour not found, skipped")
        return
    behaviors = list(archetype.get_editor_property("behaviors"))
    if any(b is not None and b.get_class().get_name() == "CreatureBehavior_ZeroGravityLunge" for b in behaviors):
        log("DA_Creature_Stalker already has a Zero-G Lunge, kept as is")
        return
    if DRY:
        log("would add a Zero-G Lunge to DA_Creature_Stalker")
        return
    lunge = unreal.new_object(cls, outer=archetype)
    behaviors.append(lunge)
    archetype.set_editor_property("behaviors", behaviors)
    save(path)
    log("DA_Creature_Stalker: Zero-G Lunge added")


def ensure_incident():
    path = INCIDENT_DIR + "/" + INCIDENT_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s already exists, kept as is" % INCIDENT_NAME)
        return
    if DRY:
        log("would create " + path)
        return
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.IncidentDefinition)
    asset = tools.create_asset(INCIDENT_NAME, INCIDENT_DIR, unreal.IncidentDefinition, factory)
    if asset is None:
        log("! could not create " + path)
        return
    tag = make_tag("Incident.Gravity")
    if tag:
        asset.set_editor_property("incident_tag", tag)
    set_props(asset, {
        "title": game_text.text("Gravité instable"),
        "description": game_text.text("Le générateur de gravité de la zone décroche : "
                                   "la gravité coupe et revient sans prévenir."),
        "resolution_hint": game_text.text("Redémarrer le générateur de gravité de la zone."),
        "initial_severity": unreal.ShipIncidentSeverity.MINOR,
        "affected_systems": tag_container("Incident.AffectsSystem.Gravity"),
        "announcement": game_text.text("Alerte : gravité artificielle instable. Accrochez-vous."),
    })
    stage = unreal.IncidentEscalationStage()
    set_props(stage, {
        "after_seconds": 240.0,
        "severity": unreal.ShipIncidentSeverity.MAJOR,
        "announcement": game_text.text("Alerte : perte totale de gravité."),
    })
    asset.set_editor_property("escalation", [stage])
    save(path)
    log("created %s (unstable, no gravity at all after 4 game minutes)" % INCIDENT_NAME)


def main():
    for step in (ensure_player, ensure_creatures, ensure_stalker_lunge, ensure_incident):
        try:
            step()
        except Exception as exc:
            log("! step failed: %s" % exc)
    unreal.log("[zero-g] ===== summary =====")
    for line in report:
        unreal.log("[zero-g] " + line)


main()
