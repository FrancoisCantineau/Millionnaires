"""Who talks in the ship, and what makes them talk. Pure data: read by crew_voices_content.py (Unreal), by
Tools/CodeChecks/check_crew_voices.py and by Tools/Voices/make_script.py. The lines are in the lines_*.py files.
"""

# id, short name, always there (the ship's computer), subtitle colour (None = DA_Speaker_* made by onboarding_setup.py), direction.
CHARACTERS = [
    ("Mara", "Mara", False, None,
     "Mécanicienne, douze ans de coursives techniques. Sèche, précise, tendre par accident. Parle du vaisseau comme d'un animal. "
     "Phrases courtes. Ne dit jamais qu'elle a peur : elle dit que quelque chose fait un drôle de bruit."),
    ("Ilya", "Ilya", False, (0.95, 0.45, 0.4),
     "Agent de sécurité, ancien militaire. Donne des consignes, compte, économise ses mots. Humour noir sans sourire. "
     "Quand il va mal, il devient encore plus bref."),
    ("Sofia", "Sofia", False, (0.55, 0.9, 0.75),
     "Infirmière. Voix douce, tremble mais finit ses phrases. Pense aux corps : souffle, mains, sommeil. Une fille, Lina, sur Europe. "
     "Quand elle va mal, elle récite des gestes de soin."),
    ("Theo", "Théo", False, (0.95, 0.85, 0.45),
     "Commis de cuisine. Bavard, drôle quand il a peur, donc souvent. Ramène tout à la nourriture. Claustrophobe. "
     "Quand il va mal, les blagues s'arrêtent."),
    ("Nadia", "Nadia", False, (0.8, 0.6, 1.0),
     "Pilote de la navette la Pétrel. Ironique, rapide, vocabulaire de vol. A passé des jours enfermée seule : ne supporte plus le silence. "
     "Quand elle va mal, elle parle trop vite."),
    ("Bram", "Bram", False, (0.7, 0.75, 0.95),
     "Steward en chef. Politesse de croisière, même au pire moment. A enfermé des passagers pour les protéger et ne sait plus où. "
     "Quand il va mal, il refait son discours d'accueil."),
    ("Officer", "l'Officier", False, (0.85, 0.85, 0.85),
     "Le personnage du début. Muet tant que le joueur le contrôle. Ensuite, dit seulement les répliques de tout le monde."),
    ("Meridian", "MERIDIAN", True, None,
     "L'ordinateur de bord. Neutre, exact, jamais menaçant : ce sont les faits qui le sont. N'explique pas, ne rassure pas, ne plaisante pas."),
]

# event, situation, place, chance, certain the first time, cooldown (s), delay (s), priority.
# Below 50 = chatter: held back during a chase and just after another line. Delays leave the first word to the
# line the mission, the relay or the shortcut already has.
TRIGGERS = [
    # The player's mission
    ("Event.Mission.LeftStartArea", "Mission.Departure", "Away", 0.8, True, 60, 9.0, 40),
    ("Event.Mission.ObjectiveCompleted", "Mission.Objective", "Away", 0.65, False, 12, 4.0, 45),
    ("Event.Mission.PressureRaised", "Mission.Pressure", "Away", 0.7, False, 60, 8.0, 45),
    ("Event.Mission.Returning", "Mission.Returning", "Away", 0.65, False, 60, 8.0, 40),
    ("Event.Mission.Succeeded", "Mission.Succeeded", None, 0.9, True, 60, 7.0, 45),
    ("Event.Mission.Failed", "Mission.Failed", "Away", 1.0, False, 60, 7.0, 52),    # lost while waiting at home: Campaign.Lost
    ("Event.Campaign.Lost", "Campaign.Lost", None, 0.7, False, 60, 10.0, 42),
    ("Event.Campaign.Relapsed", "Campaign.Relapsed", None, 0.7, False, 60, 8.0, 42),
    ("Event.Repair.Makeshift", "Repair.Makeshift", "Away", 0.7, True, 90, 3.0, 45),
    ("Event.Repair.Slipped", "Repair.Slipped", "Away", 0.7, True, 45, 1.0, 55),

    # The teams out there (their own radio lines are the Dispatch.* situations, asked by the Dispatch itself)
    ("Event.Dispatch.Agent.Dead", "Agent.Dead", None, 1.0, False, 0, 8.0, 52),
    ("Event.Dispatch.Agent.Missing", "Agent.Missing", None, 0.9, False, 0, 8.0, 48),
    ("Event.Dispatch.Agent.Found", "Agent.Found", None, 1.0, False, 0, 6.0, 48),
    ("Event.Dispatch.Agent.Recruited", "Agent.Recruited", None, 1.0, False, 0, 6.0, 45),
    ("Event.Dispatch.Mission.Failed", "Team.Failed", None, 0.6, False, 120, 10.0, 35),
    ("Event.Dispatch.Mission.Completed", "Team.Back", None, 0.4, False, 240, 12.0, 25),
    ("Event.Dispatch.Supply.Low", "Supply.Low", None, 0.6, False, 300, 10.0, 25),
    ("Event.Dispatch.Supply.Out", "Supply.Out", None, 0.9, False, 300, 10.0, 35),

    # Food (Docs/Vivres)
    ("Event.Hydroponics.Started", "Farm.Started", None, 1.0, False, 300, 8.0, 40),
    ("Event.Hydroponics.Trouble", "Farm.Trouble", None, 0.5, True, 600, 10.0, 28),
    ("Event.Hydroponics.Ripe", "Farm.Ripe", None, 0.4, True, 900, 8.0, 25),
    ("Event.Provisions.ColdLost", "Cold.Lost", None, 0.6, True, 600, 12.0, 30),
    ("Event.Provisions.RationsChanged", "Rations.Changed", None, 0.8, False, 120, 4.0, 30),
    ("Event.Provisions.CrewHungry", "Crew.Hungry", None, 0.9, False, 600, 14.0, 32),
    ("Event.Provisions.CrewStarving", "Crew.Starving", None, 1.0, False, 600, 14.0, 38),
    ("Event.Provisions.CrewFed", "Crew.Fed", None, 0.9, False, 600, 8.0, 28),
    ("Event.Need.Growl", "Stomach.Growl", "Away", 0.25, True, 900, 3.0, 25),

    ("Event.Crew.Taken", "Agent.Taken", None, 1.0, False, 0, 6.0, 48),
    ("Event.Intercom.Call.Missed", "Intercom.Missed", "Away", 0.6, False, 300, 5.0, 25),

    # The relay
    ("Event.Crew.Relay", "Relay.Takeover", None, 1.0, False, 0, 8.0, 55),
    ("Event.Crew.MemberRecovered", "Body.Saved", None, 1.0, False, 0, 7.0, 52),
    ("Event.Player.Recovered", "Player.WokeUp", None, 0.9, True, 120, 5.0, 50),

    # Shortcuts
    ("Event.Shortcut.Spotted", "Shortcut.Spotted", "Away", 0.7, True, 90, 3.0, 35),
    ("Event.Shortcut.Unlocked", "Shortcut.Open", None, 0.8, True, 60, 8.0, 40),
    ("Event.Shortcut.WrongSide", "Shortcut.WrongSide", "Away", 0.6, True, 180, 2.0, 45),

    # What lives in the ship
    ("Event.Threat.Seen", "Threat.Seen", "Away", 0.35, True, 240, 2.5, 45),
    ("Event.Threat.Lure", "Threat.Lure", "Away", 0.4, True, 300, 3.0, 40),
    ("Event.Threat.Frozen", "Threat.Frozen", "Away", 0.15, True, 600, 3.0, 45),
    ("Event.Threat.Lost", "Threat.Lost", "Away", 0.5, True, 150, 7.0, 45),
    ("Event.Threat.Wounded", "Threat.Wounded", "Away", 0.4, False, 180, 5.0, 45),
    ("Event.Threat.Killed", "Threat.Killed", "Away", 0.7, True, 90, 5.0, 45),
    ("Event.Nest.Discovered", "Nest.Discovered", "Away", 0.8, True, 180, 3.0, 45),
    ("Event.Nest.Destroyed", "Nest.Destroyed", "Away", 0.7, True, 120, 5.0, 40),
    ("Event.Growth.HeartDestroyed", "Growth.Heart", "Away", 0.8, True, 120, 5.0, 40),
    ("Event.Growth.BreachOpened", "Growth.Breach", None, 0.4, True, 600, 6.0, 30),

    # The light. Its first signs must teach: what it wants, and to switch off the lamp.
    ("Event.Apex.Stirring", "Apex.Stirring", None, 0.5, True, 900, 8.0, 30),
    ("Event.Apex.Near", "Apex.Near", "Away", 0.8, True, 300, 4.0, 56),
    ("Event.Apex.Manifested", "Apex.Manifested", "Away", 0.9, True, 240, 2.0, 58),
    ("Event.Apex.Touched", "Apex.Touched", "Away", 0.8, True, 120, 3.0, 58),
    ("Event.Apex.Drank", "Apex.Drank", "Away", 0.4, True, 240, 4.0, 52),
    ("Event.Apex.Left", "Apex.Left", "Away", 0.8, True, 240, 9.0, 45),

    # What the player carries
    ("Event.Flashlight.BatteryLow", "Flashlight.Low", "Away", 0.6, True, 420, 2.0, 45),
    ("Event.Weapon.Broken", "Weapon.Broken", "Away", 0.6, True, 180, 5.0, 40),

    # What the player learns of the story
    ("Event.Story.FragmentFound", "Story.Found", None, 0.4, True, 180, 7.0, 25),
    ("Event.Story.Deduced", "Story.Deduced", None, 1.0, True, 0, 6.0, 46),

    # The end of the game (Docs/Fin). MERIDIAN and the tug speak first, on the radio: see the delays of ship_story/table.py.
    ("Event.Ending.Stage", "Ending.Stage", None, 1.0, True, 0, 50.0, 46),
    ("Event.Ending.Chosen", "Ending.Chosen", None, 1.0, True, 0, 8.0, 46),
]

# event, seconds everyone holds their breath (chatter only).
HUSHES = [
    ("Event.Threat.Hunting", 25.0),
    ("Event.Threat.Attack", 20.0),
    ("Event.Apex.Manifested", 40.0),
]

# Situations asked by code, not by an event: the bridges, and the silence.
ASKED = ["Body.Found", "Body.Carried", "Idle"]
# Lists of UDispatchRadioLines: situation Dispatch.<list>, one line, said by the one out there.
DISPATCH = ["Departure", "Arrival", "WorkSuccess", "WorkPartial", "WorkFailure", "ZoneEmpty", "BackInShip", "AgentLost", "Recalled",
            "Refusal", "AgentInjured", "GearBroken", "Panic", "Fled", "Resting"]

SETTINGS = {
    "RepeatSeconds": 2700.0,
    "ChatterBelow": 50,
    "ChatterGapSeconds": 20.0,
    "MuteStress01": 0.85,
    "MuteChance": 0.35,
    "IdleSituation": "Idle",
}
IDLE_SECONDS = (150.0, 270.0)

# Words of the options of a line -> stress range of the one who opens.
MOODS = {
    "calm": (0.0, 0.45),
    "tense": (0.35, 0.75),
    "steady": (0.0, 0.7),
    "break": (0.65, 1.0),
}
