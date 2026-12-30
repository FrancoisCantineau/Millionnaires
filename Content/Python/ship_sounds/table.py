"""What makes which sound on the ship: DATA only, no Unreal import (checked by Tools/CodeChecks/check_sounds.py).

Sounds are named after SourceArt/Audio/Placeholder/manifest.json: a name stands for all its variations.
Read by sounds_setup.py, which turns this file into data assets. To replace a placeholder by a real
recording, keep the asset and reimport another file on it: nothing changes here.
"""

SOUND_DIR = "/Game/10-Arts/Audio/Placeholder"
DATA_DIR = "/Game/30-Game_Settings/Data/Sound"
SOUND_CLASS = "/Game/10-Arts/Audio/Sounds/Class/SC_World"

# ---- How far things are heard ------------------------------------------------------------------
# name: (full volume within, silent beyond (cm), sent to the reverb). 2d has no attenuation at all.
ATTENUATIONS = {
    "close": (100.0, 700.0, 0.15),
    "room": (200.0, 1800.0, 0.35),
    "loud": (350.0, 4500.0, 0.5),
    "far": (600.0, 10000.0, 0.7),
}

# ---- How places resound ------------------------------------------------------------------------
REVERBS = {
    "Cabin": {"decay_time": 0.5, "decay_hf_ratio": 0.5, "gain": 0.2, "late_gain": 0.7, "diffusion": 0.9},
    "Hall": {"decay_time": 2.6, "decay_hf_ratio": 0.6, "gain": 0.32, "late_gain": 1.2, "diffusion": 1.0},
    "Corridor": {"decay_time": 1.3, "decay_hf_ratio": 0.75, "gain": 0.3, "late_gain": 1.1, "diffusion": 0.7},
    "Machine": {"decay_time": 2.1, "decay_hf_ratio": 0.9, "gain": 0.36, "late_gain": 1.3, "diffusion": 0.6},
    "Duct": {"decay_time": 0.9, "decay_hf_ratio": 1.2, "gain": 0.45, "late_gain": 1.6, "diffusion": 0.25},
    "Hold": {"decay_time": 4.2, "decay_hf_ratio": 0.5, "gain": 0.36, "late_gain": 1.3, "diffusion": 0.9},
}

# (zone, reverb, volume, floor when neither its material nor its physical surface says it)
AREAS = [
    ("Zone.Passenger", "Hall", 0.5, "Carpet"),
    ("Zone.Passenger.Suites", "Cabin", 0.4, "Carpet"),
    ("Zone.Passenger.Restaurant", "Hall", 0.4, "Carpet"),
    ("Zone.Passenger.Atrium", "Hall", 0.6, "Hard"),
    ("Zone.Passenger.Shops", "Hall", 0.45, "Hard"),
    ("Zone.Quarter", "Corridor", 0.45, "Metal"),
    ("Zone.Quarter.Tech", "Machine", 0.5, "Metal"),
    ("Zone.Quarter.Station", "Hold", 0.4, "Hard"),
    ("Zone.Command", "Cabin", 0.35, "Hard"),
    ("Zone.Security", "Cabin", 0.4, "Hard"),
    ("Zone.Medbay", "Corridor", 0.4, "Hard"),
    ("Zone.Food", "Corridor", 0.45, "Hard"),
    ("Zone.Food.ColdStorage", "Hold", 0.4, "Metal"),
    ("Zone.Food.Hydroponics", "Hall", 0.35, "Metal"),
    ("Zone.Technical", "Machine", 0.5, "Metal"),
    ("Zone.Technical.Ducts", "Duct", 0.6, "Metal"),
    ("Zone.Engine", "Machine", 0.6, "Metal"),
    ("Zone.Cargo", "Hold", 0.6, "Metal"),
    ("Zone.Metro", "Hold", 0.55, "Hard"),
    ("Zone.Test", "Corridor", 0.4, "Metal"),
]

# ---- Ambiences (Atmosphere plugin) -------------------------------------------------------------

def bed(sound, volume=0.6, tension=(0.0, 1.0), fade=0.15, pitch=1.0, duck=False):
    return {"sound": sound, "volume": volume, "tension": tension, "fade": fade, "pitch": pitch, "duck": duck}


def scare(sound, weight, placement, distance, tension=(0.0, 1.0), volume=(0.6, 0.9), cooldown=70.0,
          impulse=0.04, calm=False):
    return {"sound": sound, "weight": weight, "placement": placement, "distance": distance, "tension": tension,
            "volume": volume, "cooldown": cooldown, "impulse": impulse, "calm": calm}


# What the fear adds on top of any place.
FEAR = [
    bed("layer_dread", 0.5, (0.3, 1.0), duck=True),
    bed("layer_heartbeat", 0.6, (0.6, 1.0), pitch=1.35),
    bed("layer_breath", 0.35, (0.7, 1.0), pitch=1.2),
]
HULL = scare("scare_hull_groan", 1.0, "DISTANT", (3000, 5500), volume=(0.5, 0.9), impulse=0.02, calm=True)
DOOR = scare("scare_distant_door", 0.8, "DISTANT", (3000, 6000), (0.1, 1.0))
KNOCK = scare("scare_metal_knock", 0.8, "BEHIND", (900, 1800), (0.25, 1.0), impulse=0.06)
SKITTER = scare("scare_vent_skitter", 0.8, "ABOVE", (300, 700), (0.3, 1.0), impulse=0.08)
STEPS = scare("scare_steps_above", 0.7, "ABOVE", (300, 600), (0.2, 1.0), impulse=0.06)
WHISPER = scare("scare_whisper", 0.4, "BEHIND", (150, 300), (0.6, 1.0), (0.35, 0.6), 180.0, 0.1)
PIPES = scare("scare_pipe_ping", 1.0, "SIDE", (500, 1200), calm=True, impulse=0.01, cooldown=40.0)
CHAIR = scare("scare_chair_drag", 0.7, "DISTANT", (1500, 2800), (0.15, 1.0))
GLASS = scare("scare_glass", 0.6, "SIDE", (900, 1800), (0.2, 1.0))
MUSIC = scare("scare_music_box", 0.3, "DISTANT", (1800, 3000), (0.35, 1.0), (0.3, 0.5), 400.0, 0.08)

# Same bounds everywhere, in seconds: (between two scares when calm, at full tension).
PACE = ((45.0, 95.0), (14.0, 28.0))

AMBIENCES = {
    # Luxury: warm, muffled, almost too quiet. What is wrong here is domestic.
    "Passenger": {"beds": [bed("bed_passenger", 0.7), bed("layer_whispers", 0.25, (0.55, 1.0))] + FEAR,
                  "scares": [CHAIR, GLASS, MUSIC, DOOR, STEPS, WHISPER], "pace": ((55.0, 110.0), (14.0, 28.0))},
    # Crew: ventilation, neon, pipes. Someone lived here an hour ago.
    "Crew": {"beds": [bed("bed_crew", 0.65)] + FEAR,
             "scares": [PIPES, DOOR, STEPS, KNOCK, HULL, WHISPER], "pace": PACE},
    # Industrial: machines cover everything, and one listens for what is not a machine.
    "Industrial": {"beds": [bed("bed_industrial", 0.75)] + FEAR,
                   "scares": [HULL, PIPES, KNOCK, SKITTER, DOOR], "pace": PACE},
    "Ducts": {"beds": [bed("bed_duct", 0.8)] + FEAR,
              "scares": [SKITTER, KNOCK, PIPES, HULL], "pace": ((30.0, 60.0), (9.0, 18.0))},
    "Hold": {"beds": [bed("bed_hold", 0.8)] + FEAR,
             "scares": [HULL, DOOR, KNOCK, SKITTER], "pace": PACE},
    "Garden": {"beds": [bed("bed_garden", 0.6)] + FEAR,
               "scares": [PIPES, GLASS, SKITTER, HULL], "pace": PACE},
    "Medbay": {"beds": [bed("bed_medbay", 0.55)] + FEAR,
               "scares": [GLASS, CHAIR, STEPS, DOOR, WHISPER], "pace": PACE},
    "Metro": {"beds": [bed("bed_metro", 0.7)] + FEAR,
              "scares": [HULL, KNOCK, DOOR, STEPS], "pace": PACE},
    # Without power: the ventilation stops, and every small noise comes through.
    "Dead": {"beds": [bed("bed_dead", 0.8)] + FEAR,
             "scares": [HULL, KNOCK, STEPS, SKITTER, DOOR, WHISPER], "pace": ((25.0, 55.0), (9.0, 18.0))},
}

# Her body: whatever carries it does not breathe, click, step nor scream like the other creatures.
APEX = "/Script/ApexCreature.ApexGlowComponent"

# ---- Events ------------------------------------------------------------------------------------

def event(id, tag, sound, place="AT_EVENT", **more):
    """more: any property of FSoundEventReaction, plus volume / pitch (ranges)."""
    return dict(id=id, tag=tag, sound=sound, place=place, **more)


EVENTS = [
    # Threats: the archetypes carry their own cries; this one is for everybody around.
    event("creature_hunt", "Event.Threat.Hunting", "creature_hunt", cooldown=8.0, max_distance=9000.0,
          except_class=APEX),

    # La Veilleuse has no throat: only what she does to the current is heard. Near = the omens, no body yet.
    event("creature_wounded", "Event.Threat.Wounded", "creature_retreat", cooldown=2.0, except_class=APEX),
    event("creature_killed", "Event.Threat.Killed", "creature_shadowstep", except_class=APEX),
    event("apex_near", "Event.Apex.Near", "apex_surge", place="LISTENER", cooldown=60.0, volume=(0.5, 0.6),
          pitch=(1.0, 1.0)),
    event("apex_drink", "Event.Apex.Drank", "apex_drink", cooldown=3.0, max_distance=6000.0),
    event("apex_touch", "Event.Apex.Touched", "apex_touch", place="LISTENER", cooldown=1.0),

    event("nest_hurt", "Event.Nest.Damaged", "nest_hurt", cooldown=0.4),
    event("nest_death", "Event.Nest.Destroyed", "nest_death", max_distance=0.0),
    event("nest_spawn", "Event.Nest.CreatureSpawned", "nest_spawn"),
    event("nest_spread", "Event.Nest.Spread", "nest_spread", max_distance=0.0, cooldown=5.0),

    event("growth_cleared", "Event.Growth.Cleared", "growth_cleared"),
    event("growth_regrow", "Event.Growth.Regrown", "growth_regrow"),
    event("growth_heart_death", "Event.Growth.HeartDestroyed", "growth_heart_death", max_distance=0.0),
    event("growth_breach", "Event.Growth.BreachOpened", "growth_breach", max_distance=0.0),
    event("torch_start", "Event.Growth.Torch.Started", "torch_start", place="ON_SENDER"),
    event("torch_stop", "Event.Growth.Torch.Stopped", "torch_stop", place="ON_SENDER"),
    event("torch_empty", "Event.Growth.Torch.Empty", "torch_empty", place="ON_SENDER"),

    event("gravity_warning", "Event.Gravity.Warning", "gravity_warning", max_distance=0.0, cooldown=2.0),
    event("gravity_lost", "Event.Gravity.Lost", "gravity_lost", max_distance=0.0, cooldown=2.0),
    event("gravity_restored", "Event.Gravity.Restored", "gravity_restored", max_distance=0.0, cooldown=2.0),
    event("gravity_impact", "Event.Gravity.Impact", "gravity_impact", magnitude_to_volume=(150.0, 900.0)),

    # Lightning has no place: it hits the whole hull. The delay is the time to feel it come through.
    event("weather_strike", "Event.Weather.Strike", "weather_strike", place="LISTENER", delay=0.35,
          magnitude_to_volume=(0.0, 1.0), cooldown=0.6, volume=(0.7, 0.95)),
    event("weather_alert", "Event.Weather.Forecast", "weather_alert", place="LISTENER", cooldown=20.0,
          volume=(0.5, 0.5), pitch=(1.0, 1.0)),

    event("train_arrive", "Event.Metro.Train.Arrived", "train_arrive"),
    event("train_start", "Event.Metro.Train.Resumed", "train_start"),
    event("train_emergency", "Event.Metro.Train.EmergencyStop", "train_emergency", max_distance=0.0),
    event("train_breakdown", "Event.Metro.Train.BrokenDown", "train_breakdown"),
    event("station_restored", "Event.Metro.Station.Restored", "station_restored"),

    # The ship itself, wherever it happens.
    event("incident_start", "Event.Incident.Triggered", "incident_start", place="LISTENER", cooldown=6.0,
          volume=(0.55, 0.65)),
    event("incident_worse", "Event.Incident.Escalated", "incident_worse", place="LISTENER", cooldown=6.0,
          volume=(0.45, 0.55)),
    event("incident_solved", "Event.Incident.Resolved", "incident_solved", place="LISTENER", cooldown=4.0,
          volume=(0.4, 0.45), pitch=(1.0, 1.0)),
    event("blackout", "Event.Incident.Triggered", "blackout", place="LISTENER", cooldown=4.0,
          required_tags=["Incident.AffectsSystem.Power"]),
    # A short circuit that ends up taking the whole zone. Major only: a cut that gets worse was dark already.
    event("blackout_late", "Event.Incident.Escalated", "blackout", place="LISTENER", cooldown=4.0,
          required_tags=["Incident.AffectsSystem.Power"], required_magnitude=(0.5, 1.5)),
    event("power_back", "Event.Incident.Resolved", "power_back", place="LISTENER", cooldown=4.0,
          required_tags=["Incident.AffectsSystem.Power"]),
    # Food: the farm coming back is heard on site, what is lost is told where the player is.
    event("farm_started", "Event.Hydroponics.Started", "power_up", place="ON_SENDER", max_distance=0.0),
    event("farm_picked", "Event.Hydroponics.Harvested", "rummage", place="ON_SENDER", cooldown=0.3),
    event("cold_lost", "Event.Provisions.ColdLost", "power_down", place="LISTENER", cooldown=10.0,
          volume=(0.35, 0.4)),
    event("sabotage_act", "Event.Sabotage.Committed", "sabotage_act", place="DISTANT", cooldown=10.0,
          max_distance=0.0),
    event("sabotage_clue", "Event.Sabotage.Revealed", "clue", place="LISTENER", volume=(0.5, 0.5)),
    event("sabotage_solved", "Event.Sabotage.Solved", "incident_solved", place="LISTENER", volume=(0.6, 0.6)),

    event("flashlight_on", "Event.Flashlight.On", "flashlight_on", place="ON_SENDER"),
    event("flashlight_off", "Event.Flashlight.Off", "flashlight_off", place="ON_SENDER"),
    event("flashlight_low", "Event.Flashlight.BatteryLow", "flashlight_dying", place="ON_SENDER", cooldown=5.0,
          volume=(0.5, 0.6)),
    event("flashlight_empty", "Event.Flashlight.BatteryEmpty", "flashlight_dying", place="ON_SENDER"),
    event("move_vault", "Event.Traversal.Started", "move_vault", place="ON_SENDER",
          required_tags=["Traversal.Move.Vault"]),
    event("move_prone", "Event.Traversal.Started", "move_prone", place="ON_SENDER",
          required_tags=["Traversal.Move.Prone"]),
    event("grip_slip", "Event.Traversal.GripSlipping", "grip_slip", place="ON_SENDER", cooldown=1.0),
    event("land_hard", "Event.Traversal.HardLanding", "land_hard", place="ON_SENDER"),
    event("knocked_out", "Event.Player.KnockedOut", "knocked_out", place="LISTENER"),
    event("wake_up", "Event.Player.Recovered", "wake_up", place="LISTENER", delay=0.5),
    event("flashlight_dimmed", "Event.Flashlight.Dimmed", "flashlight_off", place="ON_SENDER", volume=(0.5, 0.6),
          pitch=(1.15, 1.25)),
    event("flashlight_crank", "Event.Flashlight.Crank", "flashlight_crank", place="ON_SENDER", cooldown=0.5),
    # Hiding: the creatures hear every one of these too (Stealth). The doors of the lockers are in SLOTS.
    event("stealth_breath", "Event.Stealth.Breath", "breath_hidden", place="ON_SENDER", cooldown=1.0),
    event("stealth_breath_held", "Event.Stealth.BreathHeld", "breath_held", place="ON_SENDER", cooldown=0.5),
    event("stealth_gasp", "Event.Stealth.Gasp", "breath_gasp", place="ON_SENDER", cooldown=1.0),
    event("stealth_thrown", "Event.Stealth.Thrown", "throw_whoosh", place="ON_SENDER"),
    event("stealth_impact_metal", "Event.Stealth.Impact", "can_impact", required_name="Metal"),
    event("stealth_impact_glass", "Event.Stealth.Impact", "glass_break", required_name="Glass"),
    event("stealth_noisy_floor", "Event.Stealth.NoisyFloor", "step_metal", place="ON_SENDER", cooldown=0.3,
          volume=(0.7, 0.8), pitch=(0.8, 0.9)),
    # Hunger gives the player away: a creature nearby hears it too (NeedsNoise).
    event("stomach_growl", "Event.Need.Growl", "stomach_growl", place="ON_SENDER", cooldown=5.0),
    event("weapon_taken", "Event.Weapon.Taken", "item_take", cooldown=0.3),
    event("weapon_dropped", "Event.Weapon.Dropped", "machine_drop", cooldown=0.3),
    event("bag_open", "Event.Bag.Opened", "item_take", place="LISTENER", cooldown=0.3, volume=(0.3, 0.35), pitch=(0.8, 0.85)),
    event("item_dropped", "Event.Item.Dropped", "machine_drop", cooldown=0.3, volume=(0.3, 0.35), pitch=(1.2, 1.3)),
    event("weapon_hit", "Event.Weapon.Hit", "weapon_hit", cooldown=0.03, max_at_once=6),

    # Repairs held together (a valve that slips back must be heard from the other one), and the campaign.
    event("repair_held", "Event.Repair.Held", "hatch_close", max_distance=3000.0),
    event("repair_slipped", "Event.Repair.Slipped", "grip_slip", max_distance=4000.0, volume=(0.9, 1.0)),
    event("mission_closing", "Event.Campaign.Closing", "terminal_alarm", place="LISTENER", volume=(0.35, 0.4)),
    event("mission_lost", "Event.Campaign.Lost", "incident_worse", place="LISTENER", volume=(0.7, 0.8), pitch=(0.8, 0.85)),

    event("workbench_open", "Event.Upgrade.WorkbenchOpened", "workbench_open", listener_when_no_place=True),
    event("workbench_buy", "Event.Upgrade.Purchased", "workbench_work", listener_when_no_place=True),
    event("workbench_done", "Event.Upgrade.Completed", "workbench_done", listener_when_no_place=True),
    event("workbench_craft", "Event.Upgrade.Crafted", "workbench_work", listener_when_no_place=True),
    event("workbench_salvage", "Event.Upgrade.Salvaged", "salvage", listener_when_no_place=True),

    event("remote_on", "Event.Remote.Linked", "link_on", place="LISTENER", volume=(0.6, 0.6)),
    event("remote_off", "Event.Remote.Unlinked", "link_lost", place="LISTENER", volume=(0.3, 0.3)),
    event("remote_lost", "Event.Remote.SignalLost", "link_lost", place="LISTENER", volume=(0.7, 0.7)),
    event("remote_scan", "Event.Remote.Marked", "drone_scan", place="LISTENER", cooldown=1.5, volume=(0.5, 0.5)),
]

# ---- Voices: heard before being seen -------------------------------------------------------------

def voice(id, target, mode, sound, **more):
    """more: any property of FSoundActorVoice, plus volume / pitch; value = "speed" or a function name."""
    return dict(id=id, target=target, mode=mode, sound=sound, **more)


VOICES = [
    # Crouched steps are three times quieter than running ones.
    voice("player_steps", "/Script/Engine.Character", "STRIDE", "step_metal", local_player_only=True,
          value="speed", range=(150.0, 650.0), silent_below=-1.0, volume_by_value=(0.25, 0.8),
          stride_length=(166.0, 278.0), landing="land", max_at_once=1,
          surfaces={"Metal": "step_metal", "Carpet": "step_carpet", "Hard": "step_hard", "Organic": "step_organic"}),

    # A frozen creature makes no step: the silence says it stopped, the breath says where.
    voice("creature_steps", "/Script/CreatureAI.CreatureComponent", "STRIDE", "creature_step",
          value="speed", range=(80.0, 550.0), silent_below=-1.0, volume_by_value=(0.35, 1.0),
          stride_length=(110.0, 190.0), audible_distance=2500.0, except_class=APEX),
    voice("creature_breath", "/Script/CreatureAI.CreatureComponent", "INTERVAL", "creature_breath",
          interval=(3.0, 7.0), audible_distance=1100.0, max_at_once=2, except_class=APEX),
    voice("creature_click", "/Script/CreatureAI.CreatureComponent", "INTERVAL", "creature_click",
          interval=(9.0, 22.0), audible_distance=1800.0, max_at_once=2, except_class=APEX),
    # The hum of a lamp too bright, breathing with her light. Heard around the corner, before her glow is seen.
    voice("apex_hum", APEX, "LOOP", "apex_hum_loop", value="GetGlow01", volume_by_value=(0.15, 1.0),
          pitch_by_value=(0.97, 1.03), audible_distance=3000.0, max_at_once=1),
    voice("apex_lure", "/Script/ApexCreature.ApexLureComponent", "LOOP", "terminal_hum", value="IsTempting",
          audible_distance=900.0, max_at_once=2),

    # Nests: heard from a room away. The design question (should one be heard from further?) stays
    # open: the distances are VoiceDistances in DefaultGame.ini, and "sounds.distance nest_pulse 4000" in game.
    voice("nest_pulse", "/Script/CreatureNests.CreatureNestActor", "INTERVAL", "nest_pulse",
          value="GetGrowth", silent_below=0.02, volume_by_value=(0.35, 1.0), pitch_by_value=(1.25, 0.9),
          interval=(2.6, 3.4), interval_at_full_value=0.5, audible_distance=1200.0, max_at_once=3),
    voice("nest_wet", "/Script/CreatureNests.CreatureNestActor", "INTERVAL", "nest_wet",
          value="GetGrowth", silent_below=0.1, volume_by_value=(0.4, 0.9), interval=(4.0, 11.0),
          interval_at_full_value=0.6, audible_distance=700.0, max_at_once=2),

    voice("growth_creep", "/Script/OrganicGrowth.GrowthStageComponent", "LOOP", "growth_creep_loop",
          value="GetGrowth01", silent_below=0.1, volume_by_value=(0.2, 0.8), audible_distance=700.0, max_at_once=3),
    voice("growth_heart", "/Script/OrganicGrowth.GrowthHeart", "LOOP", "growth_heart_loop",
          value="IsAlive", audible_distance=2200.0, max_at_once=2),
    voice("torch", "/Script/OrganicGrowth.GrowthTorchComponent", "LOOP", "torch_loop", value="IsBurning"),
    voice("gravity_void", "/Script/ZeroGravity.ZeroGravityVolume", "LOOP", "gravity_void_loop",
          value="IsWeightless", audible_distance=2000.0, max_at_once=2),

    voice("train", "/Script/Metro.SplineFollowerComponent", "LOOP", "train_loop", value="speed",
          range=(20.0, 800.0), volume_by_value=(0.25, 1.0), pitch_by_value=(0.65, 1.1), audible_distance=9000.0,
          max_at_once=2),
    voice("automaton", "/Script/ServiceAutomata.ServiceAutomaton", "LOOP", "servo_loop", value="speed",
          range=(5.0, 250.0), volume_by_value=(0.3, 0.8), pitch_by_value=(0.8, 1.1), audible_distance=1400.0,
          max_at_once=3),
]

# ---- Empty sound slots of the other plugins ------------------------------------------------------
# class: {property: sound}. Only filled when empty: a sound chosen in a Blueprint always wins.

SLOTS = {
    "/Script/ShopSystem.ShopKiosk": {
        "ServoLoopSound": "servo_loop", "AcceptSound": "terminal_accept", "DenySound": "terminal_deny",
        "GrabSound": "machine_grab", "DropSound": "machine_drop"},
    "/Script/Passages.PassageHatch": {
        "OpenSound": "hatch_open", "CloseSound": "hatch_close", "KickSound": "hatch_kick"},
    "/Script/Passages.PassageBulkhead": {
        "WarningSound": "bulkhead_warning_loop", "MoveSound": "bulkhead_move_loop", "SlamSound": "bulkhead_slam",
        "CrankSound": "crank_loop"},
    "/Script/Passages.PassageChute": {
        "HatchSound": "hatch_open", "SlideLoop": "chute_slide_loop", "LandingSound": "chute_landing",
        "DeniedSound": "door_denied"},
    "/Script/Passages.PassageElevator": {
        "TravelLoop": "elevator_loop", "ArriveSound": "elevator_arrive", "ButtonSound": "button_press",
        "DeniedSound": "door_denied", "StuckSound": "elevator_stuck", "HatchSound": "hatch_open"},
    "/Script/Passages.PassageCrawlComponent": {"KnockSounds": "vent_knock"},
    "/Script/ShipWorld.ShipDoor": {
        "OpenSound": "door_open", "CloseSound": "door_close", "DeniedSound": "door_denied"},
    "/Script/ShipWorld.ShipElevator": {"TravelLoop": "elevator_loop", "ArriveSound": "elevator_arrive"},
    "/Script/ShipWorld.ShipAlarm": {
        "MinorKlaxon": "klaxon_minor_loop", "MajorKlaxon": "klaxon_major_loop",
        "CriticalKlaxon": "klaxon_critical_loop"},
    "/Script/LootSystem.LootContainer": {
        "OpenSound": "locker_open", "CloseSound": "locker_close", "SearchSound": "rummage",
        "LockedSound": "lock_rattle", "TakeSound": "item_take"},
    "/Script/Stealth.HidingSpotComponent": {"EnterSound": "locker_open", "LeaveSound": "locker_close"},
    "/Script/AccessControl.AccessLockComponent": {
        "UnlockSound": "lock_open", "DeniedSound": "door_denied", "ForceSound": "lock_force"},
    "/Script/ServiceAutomata.ServiceRequestButtonComponent": {"PressSound": "button_press"},
    "/Script/Intercom.IntercomButtonComponent": {"PressSound": "button_press"},
    "/Script/RemoteDrones.SpiderDrone": {"FootstepSound": "drone_step"},
    "/Script/PlanetWeather.PlanetWeatherInterferenceComponent": {
        "StaticLoop": "static_loop", "GlitchSound": "static_glitch"},
    "/Script/Survivors.SurvivorIntercom": {"CallSound": "intercom_buzzer"},
    "/Script/TraversalMoves.TraversalMovesComponent": {
        "MantleSound": "move_mantle", "HangGrabSound": "move_grab", "SlideSound": "move_slide",
        "RollSound": "move_roll"},
    "/Script/TraversalMoves.TraversalLadderVolume": {"RungSounds": "ladder_rung"},
    "/Script/WeaponSystem.WeaponDurabilityComponent": {
        "JamSound": "gun_jam", "JammedClickSound": "gun_empty", "BrokenSound": "weapon_break"},
    "/Script/Hydroponics.HydroponicControlPanel": {
        "StartSound": "repair_done", "PourSound": "rummage", "SelectSound": "button_press", "DeniedSound": "door_denied"},
    "/Script/ShipShortcuts.ShortcutHandleComponent": {"WorkLoopSound": "repair_loop", "DeniedSound": "lock_rattle"},
    "/Script/ShipShortcuts.ShortcutDoor": {"OpenSound": "lock_open", "EndSound": "hatch_open"},
    "/Script/ShipShortcuts.ShortcutLadder": {"OpenSound": "lock_open", "EndSound": "bulkhead_slam"},
    "/Script/ShipShortcuts.ShortcutDebris": {"OpenSound": "machine_drop", "PieceSound": "machine_drop"},
    "/Script/RepairPoints.RepairPointComponent": {"WorkLoopSound": "repair_loop", "DoneSound": "repair_done"},
    "/Script/WeaponSystem.AmmoWeaponComponent": {"EmptySound": "gun_empty", "ReloadSound": "gun_reload"},
    "/Script/EnemyAI.DisappearComponent": {"DisappearSound": "creature_retreat", "AppearSound": "creature_reveal"},
}

# ---- Sounds named by the settings of other plugins (Config/DefaultGame.ini) -------------------------

SETTINGS = {
    "/Script/Terminals.TerminalSettings": {
        "KeySound": "terminal_key", "HumSound": "terminal_hum", "BootSound": "terminal_boot",
        "AcceptSound": "terminal_accept", "DenySound": "terminal_deny", "AlarmSound": "terminal_alarm"},
    "/Script/Intercom.IntercomSettings": {
        "RingSound": "intercom_ring_loop", "PickUpSound": "intercom_pickup", "HangUpSound": "intercom_hangup",
        "LineBedSound": "intercom_line_loop"},
    "/Script/Metro.MetroSettings": {
        "RepairLoopSound": "repair_loop", "RepairDoneSound": "repair_done", "DefaultChime": "metro_chime"},
}

# ---- Data assets with empty sounds (filled by sounds_setup.py) -------------------------------------

CREATURE_DIR = "/Game/20-Blueprints/Ennemy/Creatures"
CREATURE_SOUNDS = {
    "notice": "creature_notice", "freeze": "creature_freeze", "unfreeze": "creature_unfreeze",
    "reveal": "creature_reveal", "retreat": "creature_retreat", "attack": "creature_attack",
    "shadow_step": "creature_shadowstep"}
# Archetypes that do not take the cries above: only these.
CREATURE_OWN_SOUNDS = {"DA_Creature_Veilleuse": {"attack": "apex_reach"}}
# Behaviour class: {property: sound}
CREATURE_BEHAVIORS = {
    "CreatureBehavior_Lure": {"sounds": "creature_lure"},
    "CreatureBehavior_VentTravel": {"knock_sounds": "vent_knock", "exit_sound": "vent_exit"},
}
SERVICE_DIR = "/Game/30-Game_Settings/Data/Service"
SERVICE_SOUNDS = {"power_down_sound": "power_down", "reboot_sound": "power_up", "malfunction_sound": "malfunction"}
# Step class: {property: sound}
SERVICE_TASKS = {"ServiceTask_CleanMess": {"scrub_sound": "scrub_loop"}}
WEAPON_DIR = "/Game/30-Game_Settings/Data/Weapons"
WEAPON_SOUND = "gun_shot"
MELEE_SOUND = "melee_swing"
# Weapons made of data alone (Weapons/Arsenal): the other sounds of their asset.
RANGED_SOUNDS = {"empty_sound": "gun_empty", "reload_sound": "gun_reload", "jam_sound": "gun_jam", "broken_sound": "weapon_break"}
MELEE_SOUNDS = {"broken_sound": "weapon_break"}
