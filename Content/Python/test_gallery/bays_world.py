"""Bays of the north side: the ship itself (light, power, doors, passages, traversal, gravity,
weather, metro, missions, infirmary). Each builder gets a build.Bay and uses its local frame:
bay.L(dx, dy, z) with dx along the hub and dy into the bay (0 = open front, 1200 = back wall)."""
import unreal

from . import util

ITEM_DIR = "/Game/30-Game_Settings/Data/Item"
INCIDENT_DIR = "/Game/30-Game_Settings/Data/Incidents"
MEZZANINE_Z = 400.0


def mezzanine(bay, dx0, dx1, dy0, dy1):
    """An upper floor (for ladders, elevators, chutes) between dx0..dx1, dy0..dy1."""
    cx, cy = (dx0 + dx1) * 0.5, (dy0 + dy1) * 0.5
    bay.P.box(bay.L(cx, cy, MEZZANINE_Z - 10), (dx1 - dx0, dy1 - dy0, 20), "Mezzanine")
    bay.P.box(bay.L(cx, dy0 + 5, MEZZANINE_Z + 50), (dx1 - dx0, 10, 100), "Railing")


def hub(bay):
    P = bay.P
    bay.shell()
    P.spawn(unreal.PlayerStart, bay.L(0, 400, 100), bay.yaw_to_hub, "PlayerStart")
    bay.sign([
        "GALERIE DE TEST - une baie par systeme (nord: le vaisseau, sud: les systemes)",
        "Chaque baie a sa zone Zone.Test.<Baie> : ship.powercut Zone.Test.<Baie> la teste",
        "Horloge : clock.status | clock.scale 20 | clock.advancehours 2",
        "Tension : atmo.tension.debug 1 | atmo.scare | atmo.tension.add 0.5",
        "Rythme (coupe ici) : pacing.on 1 | pacing.debug 1 | pacing.phase rising | pacing.nudge 2 | pacing.history",
        "Tutoriel : onboarding.list | onboarding.reset | onboarding.mode full | onboarding.open Dashboard",
        "Sante : test.damage 30 | test.heal 30 | Textes : text.list",
    ], dy=80.0, z=300.0)


def light(bay):
    P = bay.P
    bay.shell(dark=True)
    battery = util.asset(ITEM_DIR + "/DA_Item_Battery")
    item_cls = util.native_class("ItemSystem", "ItemActor")
    for i in range(3):
        a = P.spawn(item_cls, bay.L(-300 + i * 120, 500, 60), label="Battery")
        if a and battery:
            util.setp(a, "Item", battery)
    if not battery:
        util.note(bay.name, "warn", "DA_Item_Battery missing: no battery on the floor")
    bay.sign([
        "Baie sans lumiere. Lampe : touche lampe. Lecon 'La lampe' puis 'Les piles' quand elle faiblit.",
        "Ramasser une pile, l'utiliser depuis l'inventaire -> Event.Flashlight.Recharged.",
        "weather.glitch 1 5 : la lampe gresille | atmo.tension.debug 1 : le noir fait monter la tension",
    ], z=200.0)


def power(bay):
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    P.native("ShipWorld", "ShipPowerPanel", bay.L(-450, 1150, 120), bay.yaw_to_hub, "PowerPanel",
             props={"Zones": util.tags(bay.zone)})
    P.native("ShipWorld", "ShipAlarm", bay.L(0, 1100, 500), label="Alarm", props={"Zone": zone})
    P.native("ShipWorld", "MusicSpeaker", bay.L(450, 1100, 400), label="Speaker", props={"ZoneType": zone})
    for dx in (-400, 0, 400):
        P.native("ShipWorld", "ShipSpotLamp", bay.L(dx, 600, 560), label="SpotLamp", props={"ZoneType": zone})
    bay.sign([
        "ship.powercut Zone.Test.Power : lumieres, haut-parleur, alarme sur batterie. Panneau = rallumer.",
        "ship.incident %s/DA_Incident_UnauthorizedAccess Zone.Test.Power | ship.escalate | ship.incidents" % INCIDENT_DIR,
        "ship.randomincident | dispatch.status : incident courant/feu/breche/gravite assez grave = offre de reparation",
    ])


def doors(bay):
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    P.box(bay.L(0, 700, 300), (1400, 30, 600), "DoorWall")
    P.native("ShipWorld", "ShipDoor", bay.L(-350, 700, 0), 0.0, "PoweredDoor", props={"ZoneType": zone})
    P.native("ShipWorld", "ShipDoor", bay.L(350, 700, 0), 0.0, "LockedDoor",
             props={"ZoneType": zone, "bStartLocked": True})
    doc = P.native("ShipLife", "ReadableDocument", bay.L(0, 400, 100), bay.yaw_to_hub, "CodeNote",
                   props={"DocumentId": unreal.Name("TG_ArmoryCode"), "Title": unreal.Text("Note de service"),
                          "Body": unreal.Text("Code de l'armurerie : 1907. A detruire apres lecture."),
                          "KnowledgeTags": util.tags("Knowledge.Code.Armory")})
    util.note(bay.name, "todo", "LockedDoor: add an Access Lock component (Knowledge.Code.Armory) in its Blueprint "
                                "or swap it for the game's keypad door")
    bay.sign([
        "Porte de gauche : s'ouvre seule, se fige pendant ship.powercut Zone.Test.Doors.",
        "Porte de droite : verrouillee. Lire la note (code 1907, Knowledge.Code.Armory).",
    ], dy=520.0)


def passages(bay):
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    mezzanine(bay, -700, 0, 600, 1200)
    stops = []
    for h, name in ((0.0, "Bas"), (MEZZANINE_Z, "Haut")):
        s = unreal.PassageElevatorStop() if hasattr(unreal, "PassageElevatorStop") else None
        if s:
            util.setp(s, "Height", h)
            util.setp(s, "DisplayName", unreal.Text(name))
            stops.append(s)
    P.native("Passages", "PassageElevator", bay.L(-550, 450, 0), bay.yaw_to_hub, "Elevator",
             props={"Stops": stops, "Zone": zone, "bNeedsPower": True, "PassageId": unreal.Name("TG_Elevator"),
                    "bShuttleMode": True})
    P.native("Passages", "PassageBulkhead", bay.L(250, 350, 0), 0.0, "Bulkhead",
             props={"Zone": zone, "PassageId": unreal.Name("TG_Bulkhead")})
    # A low duct behind a grille: hatch, then a crawl volume.
    P.box(bay.L(450, 900, 130), (500, 30, 260), "DuctWallA")
    P.box(bay.L(450, 1100, 130), (500, 30, 260), "DuctWallB")
    P.box(bay.L(450, 1000, 125), (500, 230, 20), "DuctCeiling")
    P.native("Passages", "PassageHatch", bay.L(200, 1000, 50), 90.0, "Grille",
             props={"Zone": zone, "PassageId": unreal.Name("TG_Grille"), "LinkTag": util.tag("")})
    P.native("Passages", "PassageCrawlVolume", bay.L(450, 1000, 60), label="Crawl", scale=(2.5, 1.0, 0.6),
             props={"Zone": zone})
    P.native("Passages", "PassageChute", bay.L(-200, 900, MEZZANINE_Z), bay.yaw_to_hub, "Chute",
             props={"Zone": zone, "PassageId": unreal.Name("TG_Chute")})
    util.note(bay.name, "todo", "Chute: drag its Path spline end down to the floor of the bay")
    bay.sign([
        "Ascenseur : appeler, monter. ship.powercut Zone.Test.Passages pendant le trajet = bloque, trappe.",
        "Cloison : passage.seal Zone.Test.Passages | passage.unseal | manivelle (bruit) | passage.list",
        "Grille : vissee cote couloir, defoncer de l'interieur. Vide-ordures depuis la mezzanine (sans retour).",
    ], dy=40.0, z=520.0)


def traversal(bay):
    P = bay.P
    bay.shell()
    mezzanine(bay, 0, 700, 600, 1200)
    P.native("TraversalSystem", "LadderActor", bay.L(100, 620, 0), bay.yaw_to_back, "Ladder",
             props={"StepsCount": 14, "StepSpacing": 30.0})
    P.native("Onboarding", "OnboardingVolume", bay.L(100, 450, 120), label="LadderArea", scale=(3, 3, 2),
             props={"AreaTag": util.tag("Onboarding.Area.Ladder")})
    # Low passage: 110 cm under a slab.
    P.box(bay.L(-400, 600, 160), (400, 500, 100), "LowSlab")
    P.native("Onboarding", "OnboardingVolume", bay.L(-400, 250, 120), label="LowArea", scale=(3, 2, 2),
             props={"AreaTag": util.tag("Onboarding.Area.LowPassage")})
    # A gap to jump.
    P.box(bay.L(-500, 1000, 100), (300, 300, 200), "JumpA")
    P.box(bay.L(-150, 1000, 100), (200, 300, 200), "JumpB")
    util.note(bay.name, "todo", "Duct / ledge traversal actors need their Context Data asset: place BP versions by hand")
    traversal_moves(bay)
    bay.sign([
        "Echelle vers la mezzanine : lecon 'Les echelles' (Event.Traversal.Started, Name=Ladder).",
        "Passage bas : s'accroupir (lecon 'Passer en dessous'). Blocs : saut.",
        "Traversal Moves : Saut face aux blocs 60/100/150/190 = se hisser | en courant sur la barriere = enjamber",
        "Mur 2,4 m : sauter vers le haut = s'agripper, gauche/droite, avancer = monter, Saut dos au mur = bond",
        "Echelle libre (x450) : avancer face aux barreaux, accroupi = glisser | sprint + accroupi = glissade | X = ramper",
        "Bloc rouge = NoMantle (refuse). Niche basse = arrivee accroupie. traversal.Debug 1 pour voir les traces.",
    ], dy=30.0, z=520.0)


def traversal_moves(bay):
    """Geometry for the TraversalMoves plugin (mantle, vault, hang, free ladder, crouched mantle).
    Test props only: real levels are dressed by hand."""
    P = bay.P
    if util.native_class("TraversalMoves", "TraversalLadderVolume") is None:
        util.note(bay.name, "warn", "TraversalMoves not compiled: its test props are skipped")
        return
    # Mantle steps: 60, 100, 150, 190 cm (knee to head), 120 cm deep.
    for i, h in enumerate((60.0, 100.0, 150.0, 190.0)):
        P.box(bay.L(80 + i * 140, 160, h * 0.5), (120, 120, h), "Mantle%d" % int(h))
    # Thin barrier (vault while running), 95 cm high, 10 cm thick, floor on both sides.
    P.box(bay.L(400, 380, 47.5), (240, 10, 95), "VaultBarrier")
    # Refused block: same as Mantle100 but tagged NoMantle.
    refused = P.box(bay.L(650, 160, 50), (100, 120, 100), "NoMantleBlock")
    if refused is not None:
        refused.tags = list(refused.tags) + [unreal.Name("NoMantle")]
    # Wall with a ledge at 2.4 m to catch in mid-jump and shimmy along (2 m wide).
    P.box(bay.L(-500, 100, 120), (200, 60, 240), "HangWall")
    # Low niche on a 90 cm step: 120 cm of headroom, arrive crouched.
    P.box(bay.L(-650, 470, 45), (90, 200, 90), "NicheStep")
    P.box(bay.L(-650, 470, 230), (90, 200, 40), "NicheCeiling")
    # Free ladder against the mezzanine edge (no mesh: the volume is enough to test).
    P.native("TraversalMoves", "TraversalLadderVolume", bay.L(450, 570, 250), bay.yaw_to_hub, "FreeLadder",
             scale=(1.0, 1.0, 1.25))


def gravity(bay):
    P = bay.P
    bay.shell()
    cls = util.native_class("ZeroGravity", "ZeroGravityVolume")
    P.brush_volume(cls, bay.L(0, 600, 300), (1400, 1200, 600), "ZeroG",
                   props={"AreaTag": util.tag(bay.zone)})
    P.native("ZeroGravityShipWorldBridge", "GravityGeneratorPanel", bay.L(-600, 1150, 120), bay.yaw_to_hub,
             "Generator", props={"Zones": util.tags(bay.zone)})
    for i in range(8):
        P.physics_box(bay.L(-300 + (i % 4) * 200, 500 + (i // 4) * 250, 60), (40, 40, 40), "Crate")
    mezzanine(bay, 200, 700, 800, 1200)
    bay.sign([
        "gravity.set Zone.Test.Gravity off | unstable | normal | gravity.list | gravity.clear all",
        "ship.gravityfail Zone.Test.Gravity major (panneau a reparer) | ship.gravityrestore",
        "Se pousser (saut) contre un mur, s'agripper, propulseurs. Tirer = recul. Chocs = degats.",
        "upgrade.give Upgrade.Suit.Thrusters | upgrade.give Upgrade.Suit.Grip (combinaison)",
    ], dy=40.0, z=520.0)


def weather(bay):
    P = bay.P
    bay.shell()
    # A window: the back wall is replaced by a frame, Saturn far behind it.
    planet = P.spawn(unreal.StaticMeshActor, bay.L(0, 400000, -50000), label="Saturn",
                     extra_tags=("PlanetWeather.Planet",))
    if planet:
        planet.static_mesh_component.set_static_mesh(unreal.load_asset(util.SPHERE))
        planet.set_actor_scale3d(unreal.Vector(2000, 2000, 2000))
        planet.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    sun = P.spawn(unreal.DirectionalLight, bay.L(0, 0, 2000), label="Sun")
    P.native("PlanetWeather", "PlanetWeatherRig", bay.L(0, 2000, 0), label="WeatherRig",
             props={"Planet": planet, "Sun": sun})
    util.note(bay.name, "todo", "Weather: cut a window in the back wall (delete BackWall, or swap for glass) to see Saturn; "
                                "set the rig's shell material (planet_weather_setup.py)")
    bay.sign([
        "weather.force DA_Weather_LightningStorm 0 | weather.strike 1 | weather.glitch 1 4",
        "weather.list | weather.debug 1 | weather.stop now | clock.scale 60 pour les eclipses",
    ])


def metro(bay):
    """The network without a line: a station console to restart, the rest from the console."""
    P = bay.P
    bay.shell()
    station = P.native("Metro", "MetroStation", bay.L(0, 1000, 0), bay.yaw_to_hub, "Station",
                       props={"StationId": unreal.Name("g_cen")})
    if station:
        P.box(bay.L(0, 1060, 60), (120, 60, 120), "Desk")
        panel = util.add_component(station, "MetroServicePanelComponent", "Console", bay.name)
        if panel:
            util.setp(panel, "relative_location", unreal.Vector(0, 0, 110))
            util.setp(panel, "box_extent", unreal.Vector(60, 60, 40))
    if util.asset("/Game/30-Game_Settings/Data/Metro/DA_MetroNetwork_Ship") is None:
        util.note(bay.name, "warn", "DA_MetroNetwork_Ship missing: run py metro_content.py first")
    util.note(bay.name, "todo", "Metro: trains need a real line (spline, stations, train): test them in "
                                "L_TestProcedural1 with their network ids set")
    bay.sign([
        "Pupitre : remettre la Gare centrale (g_cen, endormie) en service. metro.list avant et apres.",
        "ship.powercut Zone.Quarter.Station : le pupitre repond 'pas de courant'. ship.powerrestore",
        "metro.cut l93 | metro.uncut | metro.damage l92 | metro.break rame_a : incidents et offres Dispatch",
        "metro.repair l92 | metro.unlock Shortcut.Metro.Switch | metro.route g_cen g_tec",
        "Rames, annonces a quai et tunnel : L_TestProcedural1 (ligne montee).",
    ], dy=30.0, z=420.0)


def mission(bay):
    P = bay.P
    bay.shell()
    P.native("ShipMission", "MissionAreaVolume", bay.L(-350, 400, 150), label="StartArea", scale=(4, 4, 3),
             props={"AreaTag": util.tag("Area.Test.Start")})
    P.native("ShipMission", "MissionAreaVolume", bay.L(350, 900, 150), label="ReturnArea", scale=(4, 4, 3),
             props={"AreaTag": util.tag("Area.Test.Return")})
    zone = util.tag(bay.zone)
    relay = P.native("RepairPoints", "RepairPoint", bay.L(0, 1200, 50), bay.yaw_to_hub, "Relay")
    if relay:
        mesh = relay.get_editor_property("mesh")
        util.setp(mesh, "StaticMesh", util.asset(util.CUBE))
        point = relay.get_editor_property("repair")
        util.setp(point, "RepairTag", util.tag("Objective.Test.Relay"))
        util.setp(point, "ProblemTag", util.tag("Incident.Power"))
        util.setp(point, "Zone", zone)
        util.setp(point, "RepairSeconds", 8.0)
        objective = util.add_component(relay, "MissionObjectiveComponent", "Objective", bay.name)
        if objective:
            util.setp(objective, "ObjectiveTag", util.tag("Objective.Test.Relay"))
    terminal = P.native("Terminals", "TerminalActor", bay.L(-350, 550, 0), bay.yaw_to_hub, "Dashboard",
                        props={"TerminalId": unreal.Name("TG_Dashboard"), "bNeedsPower": False})
    dashboard = util.asset("/Game/30-Game_Settings/Data/Terminals/DA_Terminal_ControlRoom")
    if terminal and dashboard:
        util.setp(terminal, "Definition", dashboard)
    elif not dashboard:
        util.note(bay.name, "warn", "DA_Terminal_ControlRoom missing: run py missions_content.py first, then rebuild")
    bay.sign([
        "ship.powercut Zone.Test.Mission : la mission arrive au tableau de bord (terminal TG_Dashboard).",
        "Sortir de la zone de depart, reparer le relais (8 s, bruyant), revenir : courant et prime.",
        "mission.status | mission.take 1 | mission.advance 600 (escalade) | mission.fail | repair.list",
    ])


def repair(bay):
    """Missions that follow each other: valves to hold together, then a repair in two steps with parts."""
    P = bay.P
    bay.shell()
    P.native("ShipMission", "MissionAreaVolume", bay.L(-450, 250, 150), label="Area", scale=(2.5, 2.5, 3),
             props={"AreaTag": util.tag("Area.Test.Repair")})
    zone = util.tag(bay.zone)
    points = (("ValveA", -550), ("ValveB", 550), ("Purge", -150), ("Module", 150))
    for name, dx in points:
        # As in a real level: the tag of the repair on both components, the recipe does the rest.
        actor = P.native("RepairPoints", "RepairPoint", bay.L(dx, 1100, 50), bay.yaw_to_hub, name)
        if not actor:
            continue
        util.setp(actor.get_editor_property("mesh"), "StaticMesh", util.asset(util.CUBE))
        point = actor.get_editor_property("repair")
        util.setp(point, "RepairTag", util.tag("Objective.Test." + name))
        util.setp(point, "Zone", zone)
        objective = util.add_component(actor, "MissionObjectiveComponent", "Objective", bay.name)
        if objective:
            util.setp(objective, "ObjectiveTag", util.tag("Objective.Test." + name))
    item_cls = util.native_class("ItemSystem", "ItemActor")
    for i, key in enumerate(("Tape", "PowerCell")):
        mat = util.asset("/Game/30-Game_Settings/Data/Upgrades/Materials/DA_Mat_" + key)
        item = P.spawn(item_cls, bay.L(100 + i * 100, 700, 60), label="Part_" + key)
        if item and mat:
            util.setp(item, "Item", mat)
            util.setp(item, "StackAmount", 1)
    terminal = P.native("Terminals", "TerminalActor", bay.L(-450, 500, 0), bay.yaw_to_hub, "Dashboard",
                        props={"TerminalId": unreal.Name("TG_RepairBoard"), "bNeedsPower": False})
    dashboard = util.asset("/Game/30-Game_Settings/Data/Terminals/DA_Terminal_ControlRoom")
    if terminal and dashboard:
        util.setp(terminal, "Definition", dashboard)
    if not util.asset("/Game/30-Game_Settings/Data/Campaigns/DA_Campaign_Test"):
        util.note(bay.name, "warn", "DA_Campaign_Test missing: run py campaign_content.py first, then rebuild")
    bay.sign([
        "campaign.start DA_Campaign_Test : deux vannes (murs gauche et droit) a bloquer en moins de 20 s, 90 s en tout.",
        "Ne rien faire = perdue, puis mission en deux etapes : purger, changer le module (pieces au sol).",
        "Sans les pieces : bricoler, plus long, et la panne revient au bout d'une minute.",
        "campaign.status | campaign.lose Hold | mission.status | repair.list | campaign.stop",
    ])


def shortcuts(bay):
    """One of each kind: a barred door, a folding ladder, debris to clear, an elevator to power again."""
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    mezzanine(bay, 100, 700, 700, 1200)

    # Door in a partition: barred on the back side, the way round is open on the right.
    P.box(bay.L(-620, 600, 150), (160, 20, 300), "PartitionA")
    P.box(bay.L(-300, 600, 150), (240, 20, 300), "PartitionB")
    door = P.native("ShipShortcuts", "ShortcutDoor", bay.L(-480, 600, 0), bay.yaw_to_back, "BarredDoor")
    if door:
        util.setp(door.get_editor_property("shortcut"), "ShortcutTag", util.tag("Shortcut.Test.Door"))
        for part, loc, scale in (("leaf", (0, 0, 110), (0.1, 1.2, 2.2)), ("bar", (12, 0, 110), (0.06, 1.4, 0.12))):
            mesh = door.get_editor_property(part)
            util.setp(mesh, "StaticMesh", util.asset(util.CUBE))
            util.setp(mesh, "RelativeLocation", unreal.Vector(*loc))
            util.setp(mesh, "RelativeScale3D", unreal.Vector(*scale))
        # The cube has its pivot in the middle: it slides instead of turning.
        util.setp(door, "LeafRotation", unreal.Rotator())
        util.setp(door, "LeafOffset", unreal.Vector(0, 125, 0))

    # Folding ladder at the edge of the upper floor, and the volume to climb it once down.
    climb = P.native("TraversalMoves", "TraversalLadderVolume", bay.L(250, 670, 250), bay.yaw_to_hub, "DropLadderClimb",
                     scale=(1.0, 1.0, 1.25))
    ladder = P.native("ShipShortcuts", "ShortcutLadder", bay.L(250, 690, MEZZANINE_Z), bay.yaw_to_hub, "DropLadder")
    if ladder:
        shortcut = ladder.get_editor_property("shortcut")
        util.setp(shortcut, "ShortcutTag", util.tag("Shortcut.Test.Ladder"))
        util.setp(shortcut, "LinkedActors", [climb] if climb else [])
        mesh = ladder.get_editor_property("ladder")
        util.setp(mesh, "StaticMesh", util.asset(util.CUBE))
        util.setp(mesh, "RelativeLocation", unreal.Vector(0, 0, 80))
        util.setp(mesh, "RelativeScale3D", unreal.Vector(0.08, 0.5, 3.2))
        util.setp(ladder, "DropOffset", unreal.Vector(0, 0, -320))

    # A short duct filled with crates, two pieces to take away.
    P.box(bay.L(-120, 850, 130), (20, 300, 260), "DuctWallA")
    P.box(bay.L(20, 850, 130), (20, 300, 260), "DuctWallB")
    pieces = [P.box(bay.L(-50, 830 + i * 45, 45), (100, 40, 90), "Crate%d" % i) for i in range(2)]
    debris = P.native("ShipShortcuts", "ShortcutDebris", bay.L(-50, 850, 50), bay.yaw_to_hub, "Debris",
                      props={"Pieces": pieces})
    if debris:
        util.setp(debris.get_editor_property("shortcut"), "ShortcutTag", util.tag("Shortcut.Test.Debris"))

    # Elevator out of service until the relay next to it is repaired.
    stops = []
    for h, name in ((0.0, "Bas"), (MEZZANINE_Z, "Haut")):
        s = unreal.PassageElevatorStop() if hasattr(unreal, "PassageElevatorStop") else None
        if s:
            util.setp(s, "Height", h)
            util.setp(s, "DisplayName", unreal.Text(name))
            stops.append(s)
    P.native("Passages", "PassageElevator", bay.L(550, 550, 0), bay.yaw_to_hub, "FreightElevator",
             props={"Stops": stops, "Zone": zone, "PassageId": unreal.Name("TG_FreightElevator"),
                    "LinkTag": util.tag("Shortcut.Test.Elevator"), "bShuttleMode": True})
    relay = P.native("RepairPoints", "RepairPoint", bay.L(350, 400, 50), bay.yaw_to_hub, "Relay")
    if relay:
        util.setp(relay.get_editor_property("mesh"), "StaticMesh", util.asset(util.CUBE))
        point = relay.get_editor_property("repair")
        util.setp(point, "RepairTag", util.tag("Shortcut.Test.Elevator"))
        util.setp(point, "RepairSeconds", 5.0)
    # Always there, to reach the upper floor before the ladder has dropped.
    P.native("TraversalMoves", "TraversalLadderVolume", bay.L(420, 670, 250), bay.yaw_to_hub, "WayUp",
             scale=(1.0, 1.0, 1.25))
    bay.sign([
        "Porte : barree cote fond (contourner a droite). Echelle : la decrocher d'en haut (monter par l'echelle libre x420).",
        "Debris : deux morceaux, des deux cotes. Ascenseur : hors service, refaire le relais (5 s).",
        "shortcut.list | shortcut.reset | shortcut.open all | shortcut.way | shortcut.block Shortcut.Base.ServiceDoor",
    ])


def infirmary(bay):
    P = bay.P
    bay.shell()
    P.native("PlayerRecovery", "RecoveryPoint", bay.L(-300, 900, 50), bay.yaw_to_hub, "Infirmary",
             props={"Zone": util.tag(bay.zone), "bAcceptsBodies": True, "DisplayName": unreal.Text("Infirmerie de test")})
    P.native("PlayerRecovery", "CrewRelayStart", bay.L(400, 300, 50), bay.yaw_to_hub, "RelayStart")
    P.box(bay.L(-300, 1000, 40), (200, 90, 80), "Bed")
    bay.sign([
        "crew.allow 1 puis test.damage 200 (ou crew.down) : un autre equipier reprend a l'entree.",
        "Interagir avec le corps : fouiller, puis porter. Interagir pres du lit : l'equipier est sauve.",
        "Sans crew.allow : reveil ici, 6 h plus tard | crew.carry, crew.drop, crew.wakeup",
    ])


def story(bay):
    """The story in fragments: pages to read, a terminal of the story, and the file that puts them together."""
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    for i, key in enumerate(("v_brochure", "b_notebook", "g_speech", "k_last")):
        page = P.native("StoryShipLifeBridge", "StoryDocument", bay.L(-450 + i * 300, 350, 100), bay.yaw_to_hub, "Page_" + key,
                        props={"FragmentId": unreal.Name(key)})
        mesh = page.get_editor_property("mesh") if page else None
        if mesh:
            mesh.set_static_mesh(P.cube)
            mesh.set_editor_property("relative_scale3d", unreal.Vector(0.3, 0.2, 0.03))
    cls = util.bp_class("/Game/20-Blueprints/Terminals/BP_Terminal") or util.native_class("Terminals", "TerminalActor")
    for name, dx in (("Security", -350), ("ControlRoom", 350), ("Beacon", 0)):
        definition = util.asset("/Game/30-Game_Settings/Data/Terminals/DA_Terminal_" + name)
        term = P.spawn(cls, bay.L(dx, 850, 0), bay.yaw_to_hub, "Terminal_" + name,
                       props={"Zone": zone, "TerminalId": unreal.Name("TG_Story_" + name)})
        if term and definition:
            util.setp(term, "Definition", definition)
        elif not definition:
            util.note(bay.name, "warn", "DA_Terminal_%s missing: run py story_content.py and missions_content.py first" % name)
    bay.sign([
        "Lire les pages : reutiliser ou s'eloigner pour les reposer. A gauche le poste de securite, au milieu la balise de secours, a droite le dossier de bord.",
        "story.status | story.find all | story.deduce all | story.reset",
        "La brochure donne le mot de passe du capitaine. Chaque page ouvre une piste au dossier.",
        "Fin : ending.learn start, puis la balise | ending.arrive | ending.show Door, Dark, Nominal | ending.reset",
    ], z=480.0)


def terminals(bay):
    """Retro terminal (PR 87) linked to a door, a locked armory and two cameras of the bay."""
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    P.box(bay.L(0, 800, 300), (1400, 30, 600), "TerminalWall")
    door = P.native("ShipWorld", "ShipDoor", bay.L(-350, 800, 0), 0.0, "Door", props={"ZoneType": zone})
    armory = P.native("ShipWorld", "ShipDoor", bay.L(350, 800, 0), 0.0, "Armory",
                      props={"ZoneType": zone, "bStartLocked": True})
    util.note(bay.name, "todo", "Armory door: add an Access Lock component by hand (no native actor carries one)")
    cams = []
    for i, (dx, dy) in enumerate(((-500, 300), (500, 1100))):
        cam = P.spawn(unreal.SceneCapture2D, bay.L(dx, dy, 400), bay.yaw_to_hub + 180.0 * i, "Cam%d" % (i + 1))
        if cam:
            cc = cam.get_component_by_class(unreal.SceneCaptureComponent2D)
            if cc:
                util.setp(cc, "bCaptureEveryFrame", False)
                util.setp(cc, "bCaptureOnMovement", False)
            cams.append(cam)
    definition = util.asset("/Game/30-Game_Settings/Data/Terminals/DA_Terminal_Engineering")
    cls = util.bp_class("/Game/20-Blueprints/Terminals/BP_Terminal") or util.native_class("Terminals", "TerminalActor")
    term = P.spawn(cls, bay.L(0, 400, 0), bay.yaw_to_hub, "Terminal",
                   props={"Zone": zone, "TerminalId": unreal.Name("TG_Terminal")})
    if term:
        if definition:
            util.setp(term, "Definition", definition)
        else:
            util.note(bay.name, "warn", "DA_Terminal_Engineering missing: run py terminals_content.py first")
        links = {"Door": door, "Armory": armory}
        for i, cam in enumerate(cams):
            links["Cam%d" % (i + 1)] = cam
        try:
            util.setp(term, "LinkedActors", {unreal.Name(k): v for k, v in links.items() if v})
        except Exception as exc:  # soft pointers in maps are not always settable from Python
            util.note(bay.name, "warn", "LinkedActors not set (%s): fill Door/Armory/Cam1/Cam2 by hand" % exc)
    P.native("ShipLife", "ReadableDocument", bay.L(-200, 300, 100), bay.yaw_to_hub, "BrandtPhoto",
             props={"DocumentId": unreal.Name("TG_BrandtPhoto"), "Title": unreal.Text("Photo : le Calypso, 2187"),
                    "Body": unreal.Text("Brandt sur le pont du Calypso. Au dos : CALYPSO2187."),
                    "KnowledgeTags": util.tags("Knowledge.Code.BrandtFiles")})
    bay.sign([
        "Terminal TG_Terminal : messagerie, dossier Brandt (code sur la photo), compte brandt, cameras, portes.",
        "terminal.list | terminal.power TG_Terminal off | terminal.signal TG_Terminal 0.2 | terminal.unlock <id>",
        "ship.powercut Zone.Test.Terminals : ecran eteint | weather.glitch 1 5 : parasites | Retour arriere = quitter",
    ])


def placeholder(bay):
    bay.shell()
    bay.sign(["Baie reservee : sera remplie quand la PR correspondante sera integree."])
