"""Unreal console: py campaign_content.py [--dry] [--overwrite]

Creates the repair missions that follow each other (no level is touched), under /Game/30-Game_Settings/Data:
  Incidents    what breaks down: ventilation, cold storage, water, smoke, auxiliary engine
  Repairs      DA_Repair_*: how each repair goes (time, noise, parts, points to hold together)
  Missions     DA_Mission_*: briefing, steps, radio lines, reward
  Campaigns    DA_Campaign_Main (the game), DA_Campaign_Test (bay "Repair" of L_TestGallery)

Run it after incidents_content.py, upgrades_content.py (the parts) and missions_content.py. Everything is
already listed in Config/DefaultGame.ini. What to place by hand: Docs/BoucleJouable/README.md.

The tables are also read by Tools/Balance/campaign_sim.py: keep them made of plain literals.
Times are seconds of the ship clock (75 s = one game hour). A lost problem never ends the game: it costs
something for good, and most of them cause another one further into the ship.
Existing assets are left alone unless --overwrite. Output Log, LogPython, prefix [campaign].
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DATA = "/Game/30-Game_Settings/Data"
INCIDENT_DIR = DATA + "/Incidents"
REPAIR_DIR = DATA + "/Repairs"
MISSION_DIR = DATA + "/Missions"
CAMPAIGN_DIR = DATA + "/Campaigns"
MATERIAL_DIR = DATA + "/Upgrades/Materials"

report = []
failures = []


def log(msg):
    unreal.log("[campaign] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[campaign] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# What breaks down (same columns as incidents_content.py). Only the campaign starts these.
# --------------------------------------------------------------------------------------------
INCIDENTS = [
    {"asset": "DA_Incident_Ventilation", "tag": "Incident.Ventilation",
     "title": "Ventilation bloquée",
     "description": "Les registres se sont fermés d'un coup. L'air du pont ne bouge plus.",
     "hint": "Rouvrir les registres à la main.",
     "severity": "Minor", "systems": [], "alarm": False,
     "announcement": "Circulation d'air interrompue.",
     "escalation": [
         {"after": 420.0, "severity": "Major", "systems": [], "spread": False,
          "announcement": "Qualité de l'air insuffisante."},
     ]},
    {"asset": "DA_Incident_ColdStorage", "tag": "Incident.Cooling",
     "title": "Chambre froide en panne",
     "description": "Le compresseur s'est tu. La température monte.",
     "hint": "Purger le circuit, puis changer le module du compresseur.",
     "severity": "Minor", "systems": [], "alarm": False,
     "announcement": "Température de la chambre froide hors limites.",
     "escalation": [
         {"after": 480.0, "severity": "Major", "systems": [], "spread": False,
          "announcement": "La chaîne du froid est rompue."},
     ]},
    {"asset": "DA_Incident_Water", "tag": "Incident.Water",
     "title": "Circuit d'eau à sec",
     "description": "Les pompes tournent dans le vide.",
     "hint": "Remettre le circuit en pression sur place.",
     "severity": "Minor", "systems": [], "alarm": False,
     "announcement": "Perte de pression dans le circuit d'eau.",
     "escalation": [
         {"after": 540.0, "severity": "Major", "systems": [], "spread": False,
          "announcement": "Circuit d'eau critique."},
     ]},
    {"asset": "DA_Incident_Smoke", "tag": "Incident.Smoke",
     "title": "Fumée dans les gaines",
     "description": "Les filtres sont pleins de suie. Tout ce que le vaisseau respire passe par là.",
     "hint": "Changer les filtres.",
     "severity": "Major", "systems": ["Light"], "alarm": False,
     "announcement": "Fumée dans le réseau d'air.",
     "escalation": []},
    {"asset": "DA_Incident_Propulsion", "tag": "Incident.Propulsion",
     "title": "Moteur auxiliaire arrêté",
     "description": "Sans lui, le vaisseau vit sur ses réserves de courant.",
     "hint": "Isoler le moteur, changer ses injecteurs, le relancer.",
     "severity": "Major", "systems": [], "alarm": True,
     "announcement": "Moteur auxiliaire à l'arrêt. Passage sur réserves.",
     "escalation": [
         {"after": 900.0, "severity": "Critical", "systems": [], "spread": False,
          "announcement": "Réserves de courant presque épuisées."},
     ]},
]

# --------------------------------------------------------------------------------------------
# Repairs. tag = the objective of the mission and the Repair Tag of the point placed in the level.
# parts: (key of PARTS, count). Without them, the player can patch it up: "makeshift" times longer, and the
# problem comes back 10 to 15 minutes later. hold: points of the group must all hold at the same time.
# --------------------------------------------------------------------------------------------
# key (upgrades_content.py, DA_Mat_<key>): name, stock it comes from.
PARTS = {
    "Scrap": ("ferraille", "Resource.Parts"),
    "Springs": ("pièces mécaniques", "Resource.Parts"),
    "Electronics": ("composants électroniques", "Resource.Parts"),
    "Wire": ("câble de cuivre", "Resource.Parts"),
    "Tape": ("ruban adhésif", "Resource.Tools"),
    "PowerCell": ("cellule d'énergie", "Resource.Power"),
}

REPAIRS = [
    # Ventilation: quick and quiet, but in three places of a dark deck.
    {"asset": "DA_Repair_Ventilation_DamperA", "tag": "Objective.Ventilation.DamperA", "goal": "Rouvrir le registre avant",
     "prompt": "Rouvrir le registre", "seconds": 8.0, "noise": 0.5, "parts": []},
    {"asset": "DA_Repair_Ventilation_DamperB", "tag": "Objective.Ventilation.DamperB", "goal": "Rouvrir le registre central",
     "prompt": "Rouvrir le registre", "seconds": 8.0, "noise": 0.5, "parts": []},
    {"asset": "DA_Repair_Ventilation_DamperC", "tag": "Objective.Ventilation.DamperC", "goal": "Rouvrir le registre arrière",
     "prompt": "Rouvrir le registre", "seconds": 8.0, "noise": 0.5, "parts": []},

    {"asset": "DA_Repair_KitchenFire_Gas", "tag": "Objective.KitchenFire.Gas", "goal": "Couper la vanne de gaz",
     "prompt": "Fermer la vanne de gaz", "seconds": 6.0, "noise": 0.4, "parts": []},
    {"asset": "DA_Repair_KitchenFire_SprinklerA", "tag": "Objective.KitchenFire.SprinklerA", "goal": "Déclencher l'extinction, côté fourneaux",
     "prompt": "Forcer l'extinction", "seconds": 10.0, "noise": 0.9, "parts": []},
    {"asset": "DA_Repair_KitchenFire_SprinklerB", "tag": "Objective.KitchenFire.SprinklerB", "goal": "Déclencher l'extinction, côté réserve",
     "prompt": "Forcer l'extinction", "seconds": 10.0, "noise": 0.9, "parts": []},

    {"asset": "DA_Repair_Smoke_FilterA", "tag": "Objective.Smoke.FilterA", "goal": "Changer le premier filtre",
     "prompt": "Changer le filtre", "seconds": 12.0, "noise": 0.5, "parts": [("Tape", 1)], "makeshift": 2.0},
    {"asset": "DA_Repair_Smoke_FilterB", "tag": "Objective.Smoke.FilterB", "goal": "Changer le second filtre",
     "prompt": "Changer le filtre", "seconds": 12.0, "noise": 0.5, "parts": [("Tape", 1)], "makeshift": 2.0},

    {"asset": "DA_Repair_ColdStorage_Purge", "tag": "Objective.ColdStorage.Purge", "goal": "Purger le circuit de froid",
     "prompt": "Purger le circuit", "seconds": 12.0, "noise": 1.2, "parts": []},
    {"asset": "DA_Repair_ColdStorage_Compressor", "tag": "Objective.ColdStorage.Compressor", "goal": "Changer le module du compresseur",
     "prompt": "Changer le module", "seconds": 20.0, "noise": 0.7, "parts": [("Electronics", 1), ("PowerCell", 1)], "makeshift": 2.0},

    {"asset": "DA_Repair_Freezer_Start", "tag": "Objective.Freezer.Start", "goal": "Brancher le congélateur de secours de la soute",
     "prompt": "Brancher le congélateur", "seconds": 20.0, "noise": 0.8, "parts": [("Wire", 2), ("PowerCell", 1)], "makeshift": 2.0},

    # Three valves against the pressure: each one holds 45 s, then opens again.
    {"asset": "DA_Repair_Hydroponics_ValveA", "tag": "Objective.Hydroponics.ValveA", "goal": "Bloquer la vanne du bassin",
     "prompt": "Bloquer la vanne", "seconds": 6.0, "noise": 0.7, "parts": [], "hold": ("HoldGroup.Hydroponics", 45.0)},
    {"asset": "DA_Repair_Hydroponics_ValveB", "tag": "Objective.Hydroponics.ValveB", "goal": "Bloquer la vanne des rampes",
     "prompt": "Bloquer la vanne", "seconds": 6.0, "noise": 0.7, "parts": [], "hold": ("HoldGroup.Hydroponics", 45.0)},
    {"asset": "DA_Repair_Hydroponics_ValveC", "tag": "Objective.Hydroponics.ValveC", "goal": "Bloquer la vanne de retour",
     "prompt": "Bloquer la vanne", "seconds": 6.0, "noise": 0.7, "parts": [], "hold": ("HoldGroup.Hydroponics", 45.0)},

    {"asset": "DA_Repair_Condensers_A", "tag": "Objective.Condensers.A", "goal": "Remettre le condenseur bâbord en route",
     "prompt": "Réparer le condenseur", "seconds": 16.0, "noise": 0.8, "parts": [("Springs", 1)], "makeshift": 2.0},
    {"asset": "DA_Repair_Condensers_B", "tag": "Objective.Condensers.B", "goal": "Remettre le condenseur tribord en route",
     "prompt": "Réparer le condenseur", "seconds": 16.0, "noise": 0.8, "parts": [("Springs", 1)], "makeshift": 2.0},

    # Plates hammered on the hull: the loudest work of the game.
    {"asset": "DA_Repair_CargoHull_PlateA", "tag": "Objective.CargoHull.PlateA", "goal": "Souder une plaque sur la fissure haute",
     "prompt": "Poser une plaque", "seconds": 15.0, "noise": 1.5, "parts": [("Scrap", 2)], "makeshift": 1.8},
    {"asset": "DA_Repair_CargoHull_PlateB", "tag": "Objective.CargoHull.PlateB", "goal": "Souder une plaque sur la fissure basse",
     "prompt": "Poser une plaque", "seconds": 15.0, "noise": 1.5, "parts": [("Scrap", 2)], "makeshift": 1.8},

    {"asset": "DA_Repair_Engine_Isolate", "tag": "Objective.Engine.Isolate", "goal": "Isoler le moteur du réseau",
     "prompt": "Ouvrir le disjoncteur", "seconds": 8.0, "noise": 0.5, "parts": []},
    {"asset": "DA_Repair_Engine_InjectorA", "tag": "Objective.Engine.InjectorA", "goal": "Changer l'injecteur supérieur",
     "prompt": "Changer l'injecteur", "seconds": 18.0, "noise": 0.9, "parts": [("PowerCell", 1), ("Wire", 1)], "makeshift": 2.0},
    {"asset": "DA_Repair_Engine_InjectorB", "tag": "Objective.Engine.InjectorB", "goal": "Changer l'injecteur inférieur",
     "prompt": "Changer l'injecteur", "seconds": 18.0, "noise": 0.9, "parts": [("PowerCell", 1), ("Wire", 1)], "makeshift": 2.0},
    {"asset": "DA_Repair_Engine_StarterA", "tag": "Objective.Engine.StarterA", "goal": "Armer le démarreur bâbord",
     "prompt": "Armer le démarreur", "seconds": 5.0, "noise": 1.3, "parts": [], "hold": ("HoldGroup.Engine", 30.0)},
    {"asset": "DA_Repair_Engine_StarterB", "tag": "Objective.Engine.StarterB", "goal": "Armer le démarreur tribord",
     "prompt": "Armer le démarreur", "seconds": 5.0, "noise": 1.3, "parts": [], "hold": ("HoldGroup.Engine", 30.0)},

    # Test gallery.
    {"asset": "DA_Repair_Test_Purge", "tag": "Objective.Test.Purge", "goal": "Étape 1 : purger",
     "prompt": "Purger", "seconds": 3.0, "noise": 0.5, "parts": []},
    {"asset": "DA_Repair_Test_Module", "tag": "Objective.Test.Module", "goal": "Étape 2 : changer le module",
     "prompt": "Changer le module", "seconds": 5.0, "noise": 0.5, "parts": [("Tape", 1), ("PowerCell", 1)], "makeshift": 2.0},
    {"asset": "DA_Repair_Test_ValveA", "tag": "Objective.Test.ValveA", "goal": "Tenir la vanne A",
     "prompt": "Bloquer la vanne", "seconds": 3.0, "noise": 0.5, "parts": [], "hold": ("HoldGroup.Test", 20.0)},
    {"asset": "DA_Repair_Test_ValveB", "tag": "Objective.Test.ValveB", "goal": "Tenir la vanne B",
     "prompt": "Bloquer la vanne", "seconds": 3.0, "noise": 0.5, "parts": [], "hold": ("HoldGroup.Test", 20.0)},
]

# --------------------------------------------------------------------------------------------
# Missions. steps: objectives of a step wait for the step before. cues: (trigger, speaker, line, options);
# options: at (seconds since the problem appeared), pressure, objective, cut / restore (power of a zone).
# --------------------------------------------------------------------------------------------
MISSIONS = [
    {"asset": "DA_Mission_Ventilation", "tag": "Mission.Ventilation", "title": "Ventilation du pont technique",
     "briefing": "Trois registres se sont refermés sous les quartiers. Personne n'y a touché. Il faut les rouvrir à la main, dans l'ordre qu'on veut.",
     "incident": "Incident.Ventilation", "zone": "Zone.Quarter.Tech", "money": 150,
     "steps": [["Objective.Ventilation.DamperA", "Objective.Ventilation.DamperB", "Objective.Ventilation.DamperC"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Trois registres, trois coins du pont. Commencez par le plus loin, vous rentrerez en marchant vers la lumière.", {}),
         ("AT_ELAPSED", "Meridian", "Taux de dioxyde en hausse dans les quartiers. L'équipage respire plus vite. Le reste aussi.", {"at": 300, "pressure": True}),
         ("AT_ELAPSED", "Mara", "On a la tête qui tourne, ici. Dépêchez-vous.", {"at": 600, "pressure": True}),
         ("ON_RETURNING", "Mara", "Je sens l'air. C'est bon, rentrez.", {}),
         ("ON_SUCCEEDED", "Meridian", "Circulation rétablie. Les registres ont été fermés de l'intérieur. Je n'ai pas d'explication.", {}),
     ]},
    {"asset": "DA_Mission_KitchenFire", "tag": "Mission.KitchenFire", "title": "Feu en cuisine",
     "briefing": "Le feu a pris derrière les fourneaux. Couper le gaz d'abord, puis forcer les deux têtes d'extinction. Dans l'autre ordre, on nourrit les flammes.",
     "incident": "Incident.Fire", "zone": "Zone.Food.Kitchen", "money": 200,
     "steps": [["Objective.KitchenFire.Gas"], ["Objective.KitchenFire.SprinklerA", "Objective.KitchenFire.SprinklerB"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Le gaz d'abord. J'insiste : le gaz d'abord.", {}),
         ("AT_ELAPSED", "Meridian", "Température en cuisine : deux cents degrés et en hausse.", {"at": 180, "pressure": True}),
         ("ON_OBJECTIVE_COMPLETED", "Mara", "Gaz coupé. Maintenant l'eau, vite.", {"objective": "Objective.KitchenFire.Gas"}),
         ("ON_RETURNING", "Mara", "C'est éteint ! On mangera froid, mais on mangera.", {}),
         ("ON_SUCCEEDED", "Meridian", "Incendie maîtrisé. Pertes de nourriture acceptables. Pour l'instant.", {}),
     ]},
    {"asset": "DA_Mission_Smoke", "tag": "Mission.Smoke", "title": "Suie dans les gaines",
     "briefing": "La fumée de la cuisine est partie dans les gaines, et les filtres ont lâché. Il faut ramper jusqu'à eux et en changer deux.",
     "incident": "Incident.Smoke", "zone": "Zone.Technical.Ducts", "money": 200,
     "steps": [["Objective.Smoke.FilterA", "Objective.Smoke.FilterB"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Les gaines. Pardon. Si ça gratte plus loin, vous ne bougez plus.", {}),
         ("AT_ELAPSED", "Meridian", "Des particules atteignent l'infirmerie.", {"at": 420, "pressure": True}),
         ("ON_RETURNING", "Mara", "L'air est propre. Sortez de là-dedans.", {}),
         ("ON_SUCCEEDED", "Meridian", "Filtration nominale. Il y avait des cheveux dans les anciens filtres.", {}),
     ]},
    {"asset": "DA_Mission_ColdStorage", "tag": "Mission.ColdStorage", "title": "Chambre froide",
     "briefing": "Le compresseur est mort et notre plus grosse réserve de frais tiédit. Purger le circuit, puis changer le module. Il faudra des pièces.",
     "incident": "Incident.Cooling", "zone": "Zone.Food.ColdStorage", "money": 250,
     "steps": [["Objective.ColdStorage.Purge"], ["Objective.ColdStorage.Compressor"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Vous avez les pièces ? Sinon, fouillez en route. Ou bricolez, mais ça ne tiendra pas.", {}),
         ("AT_ELAPSED", "Meridian", "Chambre froide : quatre degrés. Le givre fond.", {"at": 360, "pressure": True}),
         ("ON_OBJECTIVE_COMPLETED", "Mara", "J'ai entendu la purge d'ici. Tout le pont l'a entendue. Changez le module et partez.", {"objective": "Objective.ColdStorage.Purge"}),
         ("ON_RETURNING", "Meridian", "Compresseur en marche. Moins douze degrés dans une heure.", {}),
         ("ON_SUCCEEDED", "Mara", "Des semaines de repas sauvées. Je vous garde une part de quelque chose.", {}),
     ]},
    {"asset": "DA_Mission_Freezer", "tag": "Mission.Freezer", "title": "Congélateur de secours",
     "briefing": "La chambre froide est perdue, mais il reste un congélateur dans la soute. Le brancher avant que le reste ne tourne. La soute est loin, noire, et ses pièces sont à prendre.",
     "incident": "Incident.Cooling", "zone": "Zone.Cargo", "money": 300,
     "steps": [["Objective.Freezer.Start"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Je n'ai jamais aimé la soute. Prenez des piles.", {}),
         ("AT_ELAPSED", "Mara", "Ça commence à sentir, ici. Ce qu'on a sauvé ne tiendra pas longtemps.", {"at": 540, "pressure": True}),
         ("ON_RETURNING", "Mara", "Il tourne ! On transfère ce qui reste. Rentrez entier.", {}),
         ("ON_SUCCEEDED", "Meridian", "Une partie du frais est sauvée.", {}),
     ]},
    {"asset": "DA_Mission_Hydroponics", "tag": "Mission.Hydroponics", "title": "Pompes des serres",
     "briefing": "Les serres se vident. Trois vannes à bloquer pour remettre la pression, mais aucune ne tient seule : il faut que les trois soient fermées en même temps. Moins d'une minute entre la première et la dernière.",
     "incident": "Incident.Water", "zone": "Zone.Food.Hydroponics", "money": 300,
     "steps": [["Objective.Hydroponics.ValveA", "Objective.Hydroponics.ValveB", "Objective.Hydroponics.ValveC"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Repérez les trois vannes avant de toucher à la première. Après, il faudra courir.", {}),
         ("AT_ELAPSED", "Meridian", "Les racines sont à l'air libre. Les cultures tiendront encore quelques minutes.", {"at": 480, "pressure": True}),
         ("ON_RETURNING", "Mara", "La pression remonte. Vous avez couru, et tout ce qui vit là-bas le sait. Sortez.", {}),
         ("ON_SUCCEEDED", "Meridian", "Irrigation rétablie. Les serres nous nourriront encore.", {}),
     ]},
    {"asset": "DA_Mission_Condensers", "tag": "Mission.Condensers", "title": "Condenseurs des machines",
     "briefing": "Les serres ont vidé le circuit. Deux condenseurs, en salle des machines, peuvent refaire de l'eau si on les répare.",
     "incident": "Incident.Water", "zone": "Zone.Engine", "money": 350,
     "steps": [["Objective.Condensers.A", "Objective.Condensers.B"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Salle des machines. Personne n'en est remonté depuis l'incident. Faites mieux.", {}),
         ("AT_ELAPSED", "Mara", "On rationne l'eau. Ça ne plaît à personne.", {"at": 600, "pressure": True}),
         ("ON_RETURNING", "Meridian", "Condensation en cours. L'eau aura un goût.", {}),
         ("ON_SUCCEEDED", "Mara", "Un verre chacun. Aux absents.", {}),
     ]},
    {"asset": "DA_Mission_CargoHull", "tag": "Mission.CargoHull", "title": "Fissures dans la soute",
     "briefing": "La coque a cédé en deux endroits. Il faut de la ferraille pour les plaques, et il faudra frapper fort. Tout ce qui vit dans la soute va l'entendre.",
     "incident": "Incident.HullBreach", "zone": "Zone.Cargo", "money": 350,
     "steps": [["Objective.CargoHull.PlateA", "Objective.CargoHull.PlateB"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Posez une plaque, cachez-vous, écoutez. Ensuite la seconde.", {}),
         ("AT_ELAPSED", "Meridian", "La soute perd une atmosphère par heure. Et des caisses.", {"at": 360, "pressure": True}),
         ("ON_OBJECTIVE_COMPLETED", "Mara", "Une de faite. Quelque chose a bougé derrière vous. Attendez un peu avant l'autre.", {"objective": "Objective.CargoHull.PlateA"}),
         ("ON_RETURNING", "Mara", "Ça tient. Rentrez, et sans bruit cette fois.", {}),
         ("ON_SUCCEEDED", "Meridian", "Étanchéité rétablie. La soute reste à nous.", {}),
     ]},
    {"asset": "DA_Mission_AuxEngine", "tag": "Mission.AuxEngine", "title": "Moteur auxiliaire",
     "briefing": "Le moteur auxiliaire s'est arrêté : sans lui, les ponts passagers s'éteindront un par un. L'isoler, changer ses deux injecteurs, puis armer les deux démarreurs dans la même demi-minute. C'est le plus loin que vous irez.",
     "incident": "Incident.Propulsion", "zone": "Zone.Engine", "money": 600,
     "steps": [["Objective.Engine.Isolate"], ["Objective.Engine.InjectorA", "Objective.Engine.InjectorB"],
               ["Objective.Engine.StarterA", "Objective.Engine.StarterB"]],
     "cues": [
         ("ON_LEFT_START_AREA", "Mara", "Prenez tout ce que vous pouvez porter. On vous attend. On vous attendra.", {}),
         ("AT_ELAPSED", "Meridian", "Réserves à soixante pour cent. J'éteins ce qui ne sert à personne.", {"at": 420, "pressure": True}),
         ("AT_ELAPSED", "Meridian", "Réserves à trente pour cent. Je coupe la galerie marchande.", {"at": 900, "pressure": True, "cut": "Zone.Passenger.Shops"}),
         ("ON_OBJECTIVE_COMPLETED", "Mara", "Isolé. Vous pouvez mettre les mains dedans.", {"objective": "Objective.Engine.Isolate"}),
         ("ON_RETURNING", "Meridian", "Moteur auxiliaire en marche. Je rallume.", {"restore": "Zone.Passenger.Shops"}),
         ("ON_SUCCEEDED", "Mara", "Tout le pont a crié quand les lumières sont revenues. De joie, je précise.", {}),
     ]},

    # Test gallery: everything within a few metres.
    {"asset": "DA_Mission_TestSteps", "tag": "Mission.Test.Steps", "title": "Test : étapes et pièces",
     "briefing": "Purger, puis changer le module avec les pièces posées au sol. Sans elles, bricoler : la panne revient au bout d'une minute.",
     "incident": "Incident.Cooling", "zone": "Zone.Test.Repair", "money": 20, "area": "Area.Test.Repair",
     "steps": [["Objective.Test.Purge"], ["Objective.Test.Module"]],
     "cues": [("ON_OBJECTIVE_COMPLETED", "Mara", "Test : étape 1 faite, le module se change maintenant.", {"objective": "Objective.Test.Purge"}),
              ("ON_SUCCEEDED", "Meridian", "Test : réussi.", {})]},
    {"asset": "DA_Mission_TestHold", "tag": "Mission.Test.Hold", "title": "Test : deux vannes ensemble",
     "briefing": "Bloquer les deux vannes en moins de 20 secondes. La laisser passer (90 s) fait perdre la mission et ouvre la suivante.",
     "incident": "Incident.Water", "zone": "Zone.Test.Repair", "money": 20, "area": "Area.Test.Repair",
     "steps": [["Objective.Test.ValveA", "Objective.Test.ValveB"]],
     "cues": [("ON_SUCCEEDED", "Meridian", "Test : les deux vannes ont tenu ensemble.", {})]},
]

# --------------------------------------------------------------------------------------------
# Campaigns. after: (node, "ANY" | "SUCCEEDED" | "LOST"). window: seconds before it is lost (0 = never).
# effects: ("incident", asset, zone) starts it, ("end", tag, zone) ends it, ("stock", zone, resource, share lost,
# units added), ("danger", zone, delta, make the zone known). Every lost node must end its own incident, or
# its mission comes straight back; SubstationB does it on purpose: the dark stays until someone goes.
# lines: closing, last_chance, lost, relapse -> (speaker, line).
# --------------------------------------------------------------------------------------------
PACE = {"FirstDelaySeconds": 60.0, "IntervalSeconds": 600.0, "BreathSeconds": (180.0, 300.0), "IntervalFactorPerLoss": 0.97,
        "MinIntervalSeconds": 360.0, "MaxOpen": 2, "AftermathSeconds": 45.0, "ClosingShare": 0.35, "LastChanceSeconds": 120.0,
        "WindowFactorPerReturn": 0.9, "MinWindowShare": 0.75, "MakeshiftHoldSeconds": (600.0, 900.0)}

NODES = [
    # The tutorial brings it first (cue PremiereMission). Without the tutorial, it comes by itself.
    {"id": "SubstationB", "mission": "DA_Mission_SubstationB", "depth": 1, "after": [], "delay": 600.0, "repeat": 0.0, "window": 3000.0,
     "stake": "Sans elle, le noir gagne l'atelier.",
     "opened": [("incident", "DA_Incident_PowerFailure", "Zone.Technical.Substation")],
     "succeeded": [],
     "lost": [("incident", "DA_Incident_PowerFailure", "Zone.Technical.Workshop")],
     "lines": {"closing": ("Meridian", "La sous-station B surchauffe. L'atelier sera le prochain à s'éteindre."),
               "last_chance": ("Mara", "La surcharge monte, mais vous y êtes presque. Continuez."),
               "lost": ("Meridian", "L'atelier vient de s'éteindre à son tour. La sous-station attend toujours.")}},
    {"id": "Ventilation", "mission": "DA_Mission_Ventilation", "depth": 2, "after": [("SubstationB", "ANY")], "delay": 0.0, "repeat": 1500.0, "window": 1260.0,
     "stake": "Sans air, ce qui vit sous les quartiers remontera.",
     "opened": [("incident", "DA_Incident_Ventilation", "Zone.Quarter.Tech")],
     "succeeded": [("danger", "Zone.Quarter.Tech", -0.1, False)],
     "lost": [("end", "Incident.Ventilation", "Zone.Quarter.Tech"), ("danger", "Zone.Quarter.Tech", 0.25, False), ("danger", "Zone.Quarter.Deck1", 0.15, False)],
     "lines": {"closing": ("Mara", "On évacue le pont du bas. Il ne reste pas beaucoup d'air là-dedans."),
               "last_chance": ("Mara", "Vous y êtes ? Alors finissez, on tient encore deux minutes."),
               "lost": ("Meridian", "J'ai basculé sur l'air de secours. Le pont technique est abandonné. Il ne le restera pas longtemps.")}},
    {"id": "KitchenFire", "mission": "DA_Mission_KitchenFire", "depth": 3, "after": [("Ventilation", "ANY")], "delay": 0.0, "repeat": 1800.0, "window": 660.0,
     "stake": "Tout ce qui se mange en cuisine brûlera.",
     "opened": [("incident", "DA_Incident_Fire", "Zone.Food.Kitchen")],
     "succeeded": [],
     "lost": [("end", "Incident.Fire", "Zone.Food.Kitchen"), ("stock", "Zone.Food.Kitchen", "Resource.Food", 0.8, 0.0)],
     "lines": {"closing": ("Mara", "Je vois la fumée d'ici. Il reste quelques minutes, pas plus."),
               "last_chance": ("Mara", "Les portes coupe-feu tiennent encore. Deux minutes !"),
               "lost": ("Meridian", "La cuisine a brûlé. Le feu s'est éteint faute de combustible. La fumée, elle, est partie dans les gaines.")}},
    {"id": "Smoke", "mission": "DA_Mission_Smoke", "depth": 6, "after": [("KitchenFire", "LOST")], "delay": 0.0, "repeat": 1500.0, "window": 1200.0,
     "stake": "L'infirmerie ne pourra plus soigner personne.",
     "opened": [("incident", "DA_Incident_Smoke", "Zone.Technical.Ducts")],
     "succeeded": [],
     "lost": [("end", "Incident.Smoke", "Zone.Technical.Ducts"), ("stock", "Zone.Medbay.Pharmacy", "Resource.Medical", 0.5, 0.0), ("danger", "Zone.Technical.Ducts", 0.2, False)],
     "lines": {"closing": ("Mara", "On tousse tous. L'infirmerie est pleine."),
               "last_chance": ("Mara", "Encore deux minutes d'air. Continuez."),
               "lost": ("Meridian", "La pharmacie est couverte de suie. La moitié des stocks est à jeter."),
               "relapse": ("Mara", "Vos filtres de fortune viennent de lâcher. Ça fume de nouveau.")}},
    {"id": "ColdStorage", "mission": "DA_Mission_ColdStorage", "depth": 4, "after": [("Ventilation", "ANY")], "delay": 0.0, "repeat": 2100.0, "window": 1320.0,
     "stake": "Le plus gros stock de frais pourrira.",
     "opened": [("incident", "DA_Incident_ColdStorage", "Zone.Food.ColdStorage")],
     "succeeded": [],
     "lost": [("end", "Incident.Cooling", "Zone.Food.ColdStorage"), ("stock", "Zone.Food.ColdStorage", "Resource.Food.Fresh", 0.8, 0.0)],
     "lines": {"closing": ("Mara", "La viande change de couleur. Il ne reste pas longtemps."),
               "last_chance": ("Mara", "On a fermé les portes pour garder le froid. Deux minutes."),
               "lost": ("Mara", "C'est fini, tout a tourné. Il reste un congélateur dans la soute. Loin."),
               "relapse": ("Meridian", "Le module bricolé de la chambre froide a grillé.")}},
    {"id": "Freezer", "mission": "DA_Mission_Freezer", "depth": 7, "after": [("ColdStorage", "LOST")], "delay": 0.0, "repeat": 1500.0, "window": 1500.0,
     "stake": "Le peu de frais sauvé sera perdu aussi.",
     "opened": [("danger", "Zone.Cargo", 0.0, True), ("incident", "DA_Incident_ColdStorage", "Zone.Cargo")],
     "succeeded": [("stock", "Zone.Food.ColdStorage", "Resource.Food.Fresh", 0.0, 6.0)],
     "lost": [("end", "Incident.Cooling", "Zone.Cargo"), ("stock", "Zone.Food.ColdStorage", "Resource.Food.Fresh", 1.0, 0.0)],
     "lines": {"closing": ("Mara", "Ce qu'on a sauvé commence à fondre."),
               "last_chance": ("Mara", "On a tout emballé dans des couvertures. Deux minutes."),
               "lost": ("Mara", "On a tout jeté dans le sas. On vivra de conserves."),
               "relapse": ("Mara", "Votre branchement de la soute vient de sauter.")}},
    {"id": "Hydroponics", "mission": "DA_Mission_Hydroponics", "depth": 5, "after": [("ColdStorage", "ANY")], "delay": 0.0, "repeat": 2700.0, "window": 1320.0,
     "stake": "Les seules cultures du vaisseau mourront.",
     "opened": [("danger", "Zone.Food.Hydroponics", 0.0, True), ("incident", "DA_Incident_Water", "Zone.Food.Hydroponics")],
     "succeeded": [("stock", "Zone.Food.Hydroponics", "Resource.Water", 0.0, 8.0)],
     "lost": [("end", "Incident.Water", "Zone.Food.Hydroponics"), ("stock", "Zone.Food.Hydroponics", "Resource.Food.Fresh", 0.7, 0.0),
              ("stock", "Zone.Food.Hydroponics", "Resource.Water", 0.7, 0.0)],
     "lines": {"closing": ("Meridian", "Les feuilles jaunissent. Perte des cultures imminente."),
               "last_chance": ("Mara", "Les racines gardent un peu d'eau. Deux minutes !"),
               "lost": ("Meridian", "Les cultures ont séché. Il faudra refaire de l'eau en salle des machines.")}},
    {"id": "Condensers", "mission": "DA_Mission_Condensers", "depth": 8, "after": [("Hydroponics", "LOST")], "delay": 0.0, "repeat": 1800.0, "window": 1500.0,
     "stake": "L'eau potable sera rationnée pour de bon.",
     "opened": [("incident", "DA_Incident_Water", "Zone.Engine")],
     "succeeded": [("stock", "Zone.Food.Hydroponics", "Resource.Water", 0.0, 12.0)],
     "lost": [("end", "Incident.Water", "Zone.Engine"), ("stock", "Zone.Food.Hydroponics", "Resource.Water", 0.5, 0.0)],
     "lines": {"closing": ("Mara", "Les réservoirs sonnent creux."),
               "last_chance": ("Mara", "On boit les dernières bouteilles. Deux minutes."),
               "lost": ("Meridian", "Rationnement maximal. Un verre par jour."),
               "relapse": ("Meridian", "Les condenseurs rafistolés se sont arrêtés.")}},
    {"id": "CargoHull", "mission": "DA_Mission_CargoHull", "depth": 7, "after": [("ColdStorage", "ANY"), ("KitchenFire", "ANY")], "delay": 0.0, "repeat": 2700.0, "window": 1140.0,
     "stake": "La moitié des réserves de la soute partira dans le vide.",
     "opened": [("danger", "Zone.Cargo", 0.0, True), ("incident", "DA_Incident_HullLeak", "Zone.Cargo")],
     "succeeded": [("danger", "Zone.Cargo", -0.1, False)],
     "lost": [("end", "Incident.HullBreach", "Zone.Cargo"), ("stock", "Zone.Cargo", "Resource", 0.5, 0.0), ("danger", "Zone.Cargo", 0.2, False)],
     "lines": {"closing": ("Meridian", "La fissure s'élargit. Je devrai sceller la soute."),
               "last_chance": ("Meridian", "Je retarde la fermeture des portes. Deux minutes, Officier."),
               "lost": ("Meridian", "J'ai ouvert la soute au vide pour sauver la coque. La moitié des réserves est dehors."),
               "relapse": ("Mara", "Une de vos plaques vient de sauter. On entend siffler d'ici.")}},
    {"id": "AuxEngine", "mission": "DA_Mission_AuxEngine", "depth": 9, "after": [("Hydroponics", "ANY"), ("CargoHull", "ANY")], "delay": 0.0, "repeat": 2700.0, "window": 1860.0,
     "stake": "Les ponts passagers s'éteindront.",
     "opened": [("incident", "DA_Incident_Propulsion", "Zone.Engine")],
     "succeeded": [("stock", "Zone.Cargo", "Resource.Power", 0.0, 3.0)],
     "lost": [("end", "Incident.Propulsion", "Zone.Engine"), ("incident", "DA_Incident_PowerFailure", "Zone.Passenger.Shops"),
              ("incident", "DA_Incident_PowerFailure", "Zone.Passenger.Suites"), ("danger", "Zone.Passenger", 0.15, False)],
     "lines": {"closing": ("Meridian", "Il me reste de quoi éclairer un pont. Je dois choisir lequel."),
               "last_chance": ("Meridian", "Je vous donne tout ce qui reste. Deux minutes."),
               "lost": ("Meridian", "J'ai coupé les ponts passagers. Le moteur attendra que vous soyez prêt."),
               "relapse": ("Meridian", "Les injecteurs de fortune ont fondu. Le moteur s'arrête de nouveau.")}},
]

TEST_PACE = {"FirstDelaySeconds": 3.0, "IntervalSeconds": 600.0, "BreathSeconds": (5.0, 5.0), "MaxOpen": 1, "AftermathSeconds": 3.0,
             "LastChanceSeconds": 15.0, "MakeshiftHoldSeconds": (60.0, 60.0)}

TEST_NODES = [
    {"id": "Hold", "mission": "DA_Mission_TestHold", "depth": 1, "after": [], "delay": 0.0, "repeat": 0.0, "window": 90.0,
     "stake": "Test : perdue au bout de 90 s.",
     "opened": [("incident", "DA_Incident_Water", "Zone.Test.Repair")], "succeeded": [],
     "lost": [("end", "Incident.Water", "Zone.Test.Repair")],
     "lines": {"closing": ("Mara", "Test : bientôt trop tard."), "last_chance": ("Mara", "Test : 15 secondes de sursis."),
               "lost": ("Meridian", "Test : perdue. La mission suivante arrive.")}},
    {"id": "Steps", "mission": "DA_Mission_TestSteps", "depth": 2, "after": [("Hold", "ANY")], "delay": 0.0, "repeat": 0.0, "window": 0.0,
     "stake": "",
     "opened": [("incident", "DA_Incident_ColdStorage", "Zone.Test.Repair")], "succeeded": [], "lost": [("end", "Incident.Cooling", "Zone.Test.Repair")],
     "lines": {"relapse": ("Mara", "Test : la réparation bricolée a lâché.")}},
]


# --------------------------------------------------------------------------------------------
# Helpers (same as missions_content.py)
# --------------------------------------------------------------------------------------------
def pythonize(name):
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    name = re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name)
    return name.lower()


def setp(obj, name, value):
    for candidate in (name, pythonize(name)):
        try:
            obj.set_editor_property(candidate, value)
            return True
        except Exception:
            continue
    fail("cannot set %s.%s" % (type(obj).__name__, name))
    return False


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is it in Config/Tags?)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    text_value = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if c.import_text(text_value):
            return c
    except Exception:
        pass
    fail("tag container %s could not be built" % (names,))
    return unreal.GameplayTagContainer()


def text(s):
    return game_text.text(s)


def make_asset(directory, name, cls):
    path = "%s/%s" % (directory, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("  = %s exists (use --overwrite to rebuild)" % path)
            return None
        asset = unreal.load_asset(path)
        if asset:
            return asset
    if DRY:
        log("  + would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", cls)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def save(asset):
    if asset and not DRY:
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)


# --------------------------------------------------------------------------------------------
# Builders
# --------------------------------------------------------------------------------------------
def severity(name):
    return getattr(unreal.ShipIncidentSeverity, name.upper())


def systems(names):
    return tags(*["Incident.AffectsSystem." + n for n in names])


def build_incident(row):
    asset = make_asset(INCIDENT_DIR, row["asset"], unreal.IncidentDefinition)
    if not asset:
        return
    setp(asset, "IncidentTag", tag(row["tag"]))
    setp(asset, "Title", text(row["title"]))
    setp(asset, "Description", text(row["description"]))
    setp(asset, "ResolutionHint", text(row["hint"]))
    setp(asset, "InitialSeverity", severity(row["severity"]))
    setp(asset, "AffectedSystems", systems(row["systems"]))
    setp(asset, "bTriggersAlarm", row["alarm"])
    setp(asset, "Announcement", text(row["announcement"]))
    stages = []
    for step in row["escalation"]:
        stage = unreal.IncidentEscalationStage()
        setp(stage, "AfterSeconds", step["after"])
        setp(stage, "Severity", severity(step["severity"]))
        setp(stage, "AddSystems", systems(step["systems"]))
        setp(stage, "bSpreadToNeighbours", step["spread"])
        setp(stage, "Announcement", text(step["announcement"]))
        stages.append(stage)
    setp(asset, "Escalation", stages)
    save(asset)
    log("  + " + row["asset"])


def build_repair(row):
    asset = make_asset(REPAIR_DIR, row["asset"], unreal.RepairRecipe)
    if not asset:
        return
    setp(asset, "RepairTag", tag(row["tag"]))
    setp(asset, "Prompt", text(row["prompt"]))
    setp(asset, "RepairSeconds", row["seconds"])
    setp(asset, "NoiseLoudness", row["noise"])
    parts = []
    for key, count in row["parts"]:
        name, resource = PARTS[key]
        item = unreal.load_asset("%s/DA_Mat_%s" % (MATERIAL_DIR, key))
        if not item:
            fail("DA_Mat_%s missing (run upgrades_content.py first): %s asks for no %s" % (key, row["asset"], key))
            continue
        part = unreal.RepairPart()
        setp(part, "Item", item)
        setp(part, "Count", count)
        setp(part, "Name", text(name))
        setp(part, "Resource", tag(resource))
        parts.append(part)
    setp(asset, "Parts", parts)
    setp(asset, "bMakeshiftAllowed", True)
    setp(asset, "MakeshiftTimeFactor", row.get("makeshift", 2.0))
    if "hold" in row:
        setp(asset, "HoldGroup", tag(row["hold"][0]))
        setp(asset, "HoldSeconds", row["hold"][1])
    save(asset)
    log("  + " + row["asset"])


def make_cue(speaker, line, trigger=None, at=None, pressure=False, objective=None, cut=None, restore=None):
    c = unreal.MissionCue()
    if trigger:
        setp(c, "Trigger", getattr(unreal.MissionCueTrigger, trigger))
    if at is not None:
        setp(c, "ElapsedSeconds", float(at))
    setp(c, "bRaisesPressure", pressure)
    if objective:
        setp(c, "ObjectiveTag", tag(objective))
    setp(c, "SpeakerId", speaker)
    setp(c, "Subtitle", text(line))
    if cut:
        setp(c, "PowerCutZone", tag(cut))
    if restore:
        setp(c, "PowerRestoreZone", tag(restore))
    return c


def build_mission(row):
    asset = make_asset(MISSION_DIR, row["asset"], unreal.MissionDefinition)
    if not asset:
        return
    goals = {r["tag"]: r["goal"] for r in REPAIRS}
    objectives = [o for step in row["steps"] for o in step]
    area = row.get("area", "Area.ControlRoom")
    setp(asset, "MissionTag", tag(row["tag"]))
    setp(asset, "Title", text(row["title"]))
    setp(asset, "Briefing", text(row["briefing"]))
    setp(asset, "StartAreaTag", tag(area))
    setp(asset, "ReturnAreaTag", tag(area))
    setp(asset, "ObjectiveTags", tags(*objectives))
    labels = []
    for objective in objectives:
        label = unreal.MissionObjectiveText()
        setp(label, "ObjectiveTag", tag(objective))
        setp(label, "Description", text(goals[objective]))
        labels.append(label)
    setp(asset, "ObjectiveTexts", labels)
    steps = []
    if len(row["steps"]) > 1:
        for step in row["steps"]:
            s = unreal.MissionStep()
            setp(s, "Objectives", tags(*step))
            steps.append(s)
    setp(asset, "Steps", steps)
    setp(asset, "LinkedIncidentTag", tag(row["incident"]))
    setp(asset, "LinkedZone", tag(row["zone"]))
    setp(asset, "bEndsWithIncident", True)
    setp(asset, "bObjectivesEndIncident", True)
    reward = unreal.MissionReward()
    setp(reward, "Money", row["money"])
    setp(asset, "Reward", reward)
    setp(asset, "Cues", [make_cue(speaker, line, trigger, **options) for trigger, speaker, line, options in row["cues"]])
    save(asset)
    log("  + " + row["asset"])


def new_effect(outer, class_name, props):
    cls = getattr(unreal, class_name, None)
    if not cls:
        fail("%s missing: its plugin is disabled, the effect is left out" % class_name)
        return None
    effect = unreal.new_object(cls, outer=outer)
    for name, value in props:
        setp(effect, name, value)
    return effect


def effects(outer, rows):
    result = []
    for row in rows:
        made = None
        if row[0] == "incident":
            incident = unreal.load_asset("%s/%s" % (INCIDENT_DIR, row[1]))
            if not incident:
                fail("%s missing (run incidents_content.py first)" % row[1])
                continue
            made = new_effect(outer, "CampaignEffect_StartIncident", [("Incident", incident), ("Zone", tag(row[2]))])
        elif row[0] == "end":
            made = new_effect(outer, "CampaignEffect_EndIncidents", [("IncidentTag", tag(row[1])), ("Zone", tag(row[2]))])
        elif row[0] == "stock":
            made = new_effect(outer, "CampaignEffect_ZoneStock", [
                ("Zone", tag(row[1])), ("Resource", tag(row[2])), ("LostShare", row[3]), ("AddedUnits", row[4])])
        elif row[0] == "danger":
            made = new_effect(outer, "CampaignEffect_ZoneDanger", [
                ("Zone", tag(row[1])), ("DangerDelta", row[2]), ("bMakeKnown", row[3])])
        if made:
            result.append(made)
    return result


def build_campaign(name, pace, rows):
    asset = make_asset(CAMPAIGN_DIR, name, unreal.MissionCampaignDefinition)
    if not asset:
        return
    for key, value in pace.items():
        setp(asset, key, unreal.Vector2D(*value) if isinstance(value, tuple) else value)
    nodes = []
    for row in rows:
        mission = unreal.load_asset("%s/%s" % (MISSION_DIR, row["mission"]))
        if not mission:
            fail("%s missing: node %s is left out" % (row["mission"], row["id"]))
            continue
        node = unreal.CampaignNode()
        setp(node, "Id", row["id"])
        setp(node, "Mission", mission)
        setp(node, "Depth", row["depth"])
        links = []
        for other, outcome in row["after"]:
            link = unreal.CampaignLink()
            setp(link, "Node", other)
            if outcome != "ANY":
                setp(link, "Outcome", getattr(unreal.CampaignOutcome, outcome))
            links.append(link)
        setp(node, "After", links)
        setp(node, "DelaySeconds", row["delay"])
        setp(node, "RepeatAfterSeconds", row["repeat"])
        setp(node, "WindowSeconds", row["window"])
        setp(node, "Stake", text(row["stake"]))
        for key, prop in (("closing", "ClosingCue"), ("last_chance", "LastChanceCue"), ("lost", "LostCue"), ("relapse", "RelapseCue")):
            if key in row["lines"]:
                setp(node, prop, make_cue(*row["lines"][key]))
        for key, prop in (("opened", "OpenedEffects"), ("succeeded", "SucceededEffects"), ("lost", "LostEffects")):
            setp(node, prop, effects(asset, row[key]))
        nodes.append(node)
    setp(asset, "Nodes", nodes)
    save(asset)
    log("  + %s (%d missions)" % (name, len(nodes)))


def main():
    jobs = [(build_incident, (row,)) for row in INCIDENTS]
    jobs += [(build_repair, (row,)) for row in REPAIRS]
    jobs += [(build_mission, (row,)) for row in MISSIONS]
    jobs += [(build_campaign, ("DA_Campaign_Main", PACE, NODES)), (build_campaign, ("DA_Campaign_Test", TEST_PACE, TEST_NODES))]
    for step, args in jobs:
        try:
            step(*args)
        except Exception as exc:  # keep going: every asset is independent
            fail("%s(%s) failed: %s" % (step.__name__, args[0] if isinstance(args[0], str) else args[0]["asset"], exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[campaign] ! " + f)


main()
