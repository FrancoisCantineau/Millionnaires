"""Unreal console: py incidents_content.py [--dry] [--overwrite]

Creates the problems that appear on their own while the ship clock runs, in
/Game/30-Game_Settings/Data/Incidents. Config/DefaultGame.ini ([/Script/ShipWorld.ShipWorldSettings])
already lists them (RandomIncidents, PowerCutDefinition) with the zones where they can start.
Existing assets are kept unless --overwrite is given. No level is touched.

The table below is also read by Tools/Balance (the whole-game simulation): keep it made of plain
literals. Times are seconds of the ship clock (75 s = one game hour). A problem left alone gets worse,
then reaches the neighbour zones (Zones of the same config section); it never ends the game.
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv
INCIDENT_DIR = "/Game/30-Game_Settings/Data/Incidents"

# severity: Minor, Major, Critical. systems: Incident.AffectsSystem.<name>.
# escalation "after": seconds since the start of the incident. spread: reaches the neighbour zones.
INCIDENTS = [
    {"asset": "DA_Incident_ShortCircuit", "tag": "Incident.Power",
     "title": "Court-circuit",
     "description": "Un tableau a grillé. L'éclairage de la zone lâche par morceaux.",
     "hint": "Réarmer le panneau électrique de la zone.",
     "severity": "Minor", "systems": ["Light"], "alarm": False,
     "announcement": "Défaut électrique détecté.",
     "escalation": [
         {"after": 300.0, "severity": "Major", "systems": ["Power", "Door"], "spread": False,
          "announcement": "Le défaut électrique s'étend à toute la zone."},
     ]},
    {"asset": "DA_Incident_PowerFailure", "tag": "Incident.Power",
     "title": "Coupure de courant",
     "description": "Plus de courant : lampes, portes et haut-parleurs de la zone sont morts.",
     "hint": "Réarmer le panneau électrique, ou envoyer un mécanicien.",
     "severity": "Major", "systems": ["Power", "Light", "Transit", "Door"], "alarm": True,
     "announcement": "Coupure de courant. Éclairage de secours.",
     "escalation": [
         {"after": 1200.0, "severity": "Critical", "systems": [], "spread": True,
          "announcement": "Surcharge du réseau. La coupure gagne les zones voisines."},
     ]},
    {"asset": "DA_Incident_Fire", "tag": "Incident.Fire",
     "title": "Départ de feu",
     "description": "De la fumée dans les gaines. Pour l'instant, ça tient dans une pièce.",
     "hint": "Éteindre le foyer avant qu'il prenne la zone.",
     "severity": "Minor", "systems": ["Light"], "alarm": True,
     "announcement": "Fumée détectée.",
     "escalation": [
         {"after": 300.0, "severity": "Major", "systems": ["Door"], "spread": False,
          "announcement": "Incendie. Fermeture des portes coupe-feu."},
         {"after": 900.0, "severity": "Critical", "systems": ["Power"], "spread": True,
          "announcement": "Incendie hors de contrôle. Le feu gagne les zones voisines."},
     ]},
    {"asset": "DA_Incident_HullLeak", "tag": "Incident.HullBreach",
     "title": "Fuite d'air",
     "description": "Un joint de coque siffle. La pression baisse lentement.",
     "hint": "Colmater la fuite sur place.",
     "severity": "Minor", "systems": [], "alarm": False,
     "announcement": "Baisse de pression détectée.",
     "escalation": [
         {"after": 480.0, "severity": "Major", "systems": ["Door"], "spread": False,
          "announcement": "Dépressurisation. Fermeture des portes étanches."},
     ]},
]

failures = []


def log(message):
    unreal.log("[incidents] " + message)


def fail(message):
    unreal.log_warning("[incidents] ! " + message)
    failures.append(message)


def setp(obj, name, value):
    try:
        obj.set_editor_property(name, value)
    except Exception as exc:  # a renamed property must not stop the whole setup
        fail("cannot set %s.%s: %s" % (type(obj).__name__, name, exc))


def tag(name):
    value = unreal.GameplayTag()
    if not value.import_text('(TagName="%s")' % name):
        fail("gameplay tag %s could not be built" % name)
    return value


def systems(names):
    container = unreal.GameplayTagContainer()
    text = ",".join('(TagName="Incident.AffectsSystem.%s")' % n for n in names)
    if names and not container.import_text("(GameplayTags=(%s))" % text):
        fail("systems %s could not be built" % ", ".join(names))
    return container


def severity(name):
    return getattr(unreal.ShipIncidentSeverity, name.upper())


def make_asset(name):
    path = "%s/%s" % (INCIDENT_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("= %s exists (use --overwrite to rebuild)" % path)
            return None
        return unreal.load_asset(path)
    if DRY:
        log("+ would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.IncidentDefinition)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, INCIDENT_DIR, unreal.IncidentDefinition, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def build(row):
    asset = make_asset(row["asset"])
    if not asset or DRY:
        return
    setp(asset, "incident_tag", tag(row["tag"]))
    setp(asset, "title", game_text.text(row["title"]))
    setp(asset, "description", game_text.text(row["description"]))
    setp(asset, "resolution_hint", game_text.text(row["hint"]))
    setp(asset, "initial_severity", severity(row["severity"]))
    setp(asset, "affected_systems", systems(row["systems"]))
    setp(asset, "triggers_alarm", row["alarm"])
    setp(asset, "announcement", game_text.text(row["announcement"]))
    stages = []
    for step in row["escalation"]:
        stage = unreal.IncidentEscalationStage()
        setp(stage, "after_seconds", step["after"])
        setp(stage, "severity", severity(step["severity"]))
        setp(stage, "add_systems", systems(step["systems"]))
        setp(stage, "spread_to_neighbours", step["spread"])
        setp(stage, "announcement", game_text.text(step["announcement"]))
        stages.append(stage)
    setp(asset, "escalation", stages)
    unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
    log("+ %s" % row["asset"])


def main():
    if not hasattr(unreal, "IncidentDefinition"):
        fail("IncidentDefinition missing (ShipWorld not compiled?)")
        return
    for row in INCIDENTS:
        try:
            build(row)
        except Exception as exc:  # keep going: every asset is independent
            fail("%s: %s" % (row["asset"], exc))
    log("done, %d problem(s)%s" % (len(failures), " (dry run)" if DRY else ""))


main()
