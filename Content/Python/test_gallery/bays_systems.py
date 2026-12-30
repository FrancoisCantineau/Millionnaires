"""Bays of the south side: the systems around the player (loot, shop, service automata, intercom,
survivors, sabotage, lost crew, workbench, crew moments, creatures, Dispatch). Same local frame as
bays_world: bay.L(dx, dy, z), dy = depth into the bay."""
import unreal

from . import util

DATA = "/Game/30-Game_Settings/Data"
CREATURES = "/Game/20-Blueprints/Ennemy/Creatures"


def room(bay, dx, dy, w, d, label="Room"):
    """Three walls of a small closed room opening toward the hub (door gap of 200 cm in the front)."""
    P = bay.P
    P.box(bay.L(dx, dy + d, 150), (w, 20, 300), label + "Back")
    for s in (-1, 1):
        P.box(bay.L(dx + s * w * 0.5, dy + d * 0.5, 150), (20, d, 300), label + "Side")
    side = (w - 200.0) * 0.5
    for s in (-1, 1):
        P.box(bay.L(dx + s * (100 + side * 0.5), dy, 150), (side, 20, 300), label + "Front")
    return bay.L(dx, dy, 0)


def loot_drop(item, quantity=1):
    d = unreal.LootDrop() if hasattr(unreal, "LootDrop") else None
    if d and item:
        util.setp(d, "Item", item)
        util.setp(d, "Quantity", quantity)
    return d


def loot(bay):
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    battery = util.asset(DATA + "/Item/DA_Item_Battery")
    food = util.asset(DATA + "/Item/DA_Food")
    scrap = util.asset(DATA + "/Upgrades/Materials/DA_Mat_Scrap")
    fixed = [d for d in (loot_drop(battery), loot_drop(food, 2), loot_drop(scrap, 3)) if d]
    P.native("LootSystem", "LootContainer", bay.L(-450, 1100, 0), bay.yaw_to_hub, "Locker",
             props={"FixedItems": fixed, "bUseZoneDistribution": False, "EmptyChance": 0.0,
                    "PersistentId": unreal.Name("TG_Locker"), "Zone": zone})
    P.native("LootSystem", "LootContainer", bay.L(0, 1100, 0), bay.yaw_to_hub, "ZoneLocker",
             props={"Zone": zone, "bUseZoneDistribution": True, "PersistentId": unreal.Name("TG_ZoneLocker"),
                    "ContainerTags": util.tags("Container.Locker")})
    P.native("LootSystem", "LootContainer", bay.L(450, 1100, 0), bay.yaw_to_hub, "LockedLocker",
             props={"FixedItems": fixed, "bStartLocked": True, "EmptyChance": 0.0,
                    "PersistentId": unreal.Name("TG_LockedLocker"), "Zone": zone})
    P.native("Onboarding", "OnboardingVolume", bay.L(-450, 800, 120), label="LockerArea", scale=(3, 3, 2),
             props={"AreaTag": util.tag("Onboarding.Area.Locker.First")})
    util.note(bay.name, "todo", "Loot containers: give them a mesh in a Blueprint child if the C++ default is empty; "
                                "ZoneLocker needs stocks for Zone.Test.Loot (Project Settings > Zone Resources)")
    bay.sign([
        "Casier gauche : contenu fixe (pile, rations, ferraille). Lecon 'Fouiller un casier'.",
        "Casier du milieu : tire dans les stocks de la zone. Droite : verrouille.",
    ], dy=300.0)


def shop(bay):
    P = bay.P
    bay.shell()
    P.native("ShopSystem", "ShopKiosk", bay.L(0, 1000, 0), bay.yaw_to_hub, "Kiosk",
             props={"KioskName": unreal.Text("Boutique de test"), "PowerZone": util.tag(bay.zone),
                    "PersistentId": unreal.Name("TG_Kiosk")})
    util.note(bay.name, "todo", "Shop: set the kiosk's Catalog (a UShopCatalog asset) and give the player credits "
                                "(DA_Item_Credits)")
    bay.sign([
        "Vitrine a bras articule : choisir, payer, le bras va chercher l'objet.",
        "ship.powercut Zone.Test.Shop : la vitrine s'arrete. Credits : DA_Item_Credits.",
    ], dy=400.0)


def service(bay):
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    robots = (("DA_Service_Bartender", -450, 700), ("DA_Service_Cleaner", 0, 500), ("DA_Service_Porter", 450, 700))
    for name, dx, dy in robots:
        a = P.native("ServiceAutomata", "ServiceAutomaton", bay.L(dx, dy, 100), bay.yaw_to_hub, name.split("_")[-1])
        comp = util.component(a, "ServiceAutomatonComponent")
        profile = util.asset(DATA + "/Service/" + name)
        if comp and profile:
            util.setp(comp, "Profile", profile)
            util.setp(comp, "PowerZone", zone)
            util.setp(comp, "PersistentId", unreal.Name("TG_" + name))
        elif a:
            util.note(bay.name, "warn", "%s: profile or component missing (run service_setup.py)" % name)
    for name, dx in (("DA_Service_CoffeeMachine", -300), ("DA_Service_Snacks", 300)):
        a = P.native("ServiceAutomata", "ServiceDispenser", bay.L(dx, 1150, 0), bay.yaw_to_hub, name.split("_")[-1])
        comp = util.component(a, "ServiceAutomatonComponent")
        profile = util.asset(DATA + "/Service/" + name)
        if comp and profile:
            util.setp(comp, "Profile", profile)
            util.setp(comp, "PowerZone", zone)
    P.native("ServiceAutomata", "ServiceCallPanel", bay.L(-650, 300, 120), 0.0, "CallPanel")
    P.native("ServiceAutomata", "ServiceMess", bay.L(200, 300, 0), label="Mess")
    bay.sign([
        "service.list | service.request all <RequestId> | service.malfunction all 20 | service.power all mainsoff",
        "ship.powercut Zone.Test.Service : batterie, gel, redemarrage. Distributeurs : cafe, en-cas.",
    ], dy=30.0, z=420.0)


def intercom(bay):
    P = bay.P
    bay.shell()
    P.native("Intercom", "IntercomStation", bay.L(0, 1150, 120), bay.yaw_to_hub, "Console",
             props={"bIsConsole": True, "StationName": unreal.Text("Salle de commandes (test)")})
    for dx, name in ((-500, "Cuisine"), (500, "Infirmerie")):
        P.native("Intercom", "IntercomStation", bay.L(dx, 600, 120), bay.yaw_to_hub, "Station",
                 props={"StationName": unreal.Text(name), "LocationTag": util.tag(bay.zone)})
    bay.sign([
        "intercom.call Nadia : un appel (l'origine s'affiche, pas l'appelant). intercom.answer Where|Who|Personal",
        "intercom.call Nadia fake : la Mimique (rejoue des phrases deja entendues). intercom.list",
        "Preuves contre la Mimique : la navette 'la Petrel', la chanson 'Les Marees de Titan'.",
    ], dy=300.0)


def survivors(bay):
    P = bay.P
    bay.shell()
    room(bay, 0, 600, 800, 500, "Hideout")
    P.native("Survivors", "SurvivorIntercom", bay.L(-150, 590, 120), bay.yaw_to_hub, "DoorIntercom",
             props={"SurvivorId": unreal.Name("Lenoir"), "bIsDoor": True, "Zone": util.tag(bay.zone)})
    util.note(bay.name, "todo", "Survivors: put an NPC with a Survivor component (Definition DA_Survivor_Lenoir) inside "
                                "the hideout and link it to the DoorIntercom (Survivor)")
    bay.sign([
        "Frapper a la porte : Isadora Lenoir marchande (argent, informations). Elle peut mentir.",
        "survivors.list | survivors.trust Lenoir 0.5 | survivors.reset",
    ], dy=40.0, z=420.0)


def sabotage(bay):
    P = bay.P
    bay.shell()
    P.native("Sabotage", "SabotageSite", bay.L(450, 900, 0), bay.yaw_to_hub, "Site",
             props={"SiteId": unreal.Name("TG_Substation"), "Zone": util.tag(bay.zone),
                    "AcceptedActs": util.tags("Sabotage.Act.Power")})
    P.native("Sabotage", "SabotageBoard", bay.L(-300, 1150, 150), bay.yaw_to_hub, "Board")
    for i, sid in enumerate(("Vandermeer", "Lenoir", "Massa", "Roux", "Brandt", "Meridian")):
        P.native("Sabotage", "SabotageSuspectCard", bay.L(-650 + i * 140, 1100, 60), bay.yaw_to_hub, "Card_" + sid,
                 props={"SuspectId": unreal.Name(sid)})
    bay.sign([
        "sabotage.start | sabotage.act (preparation au site : y courir = pris sur le fait)",
        "sabotage.status | sabotage.hint | sabotage.accuse <Id> (carte : appuyer deux fois)",
    ], dy=300.0, z=420.0)


def rescue(bay):
    P = bay.P
    bay.shell()
    room(bay, -300, 500, 600, 500, "CrewRoom")
    door = P.native("ShipWorld", "ShipDoor", bay.L(-300, 500, 0), 0.0, "RoomDoor", props={"bStartLocked": True})
    P.native("CrewRescue", "CrewRescueSite", bay.L(-300, 800, 50), bay.yaw_to_hub, "Site",
             props={"SiteId": unreal.Name("TG_RescueSite"), "RoomDoor": door})
    P.native("LootSystem", "LootContainer", bay.L(450, 1100, 0), bay.yaw_to_hub, "KeyLocker",
             props={"PersistentId": unreal.Name("TG_KeyLocker"), "EmptyChance": 0.0}, extra_tags=("Crew.KeyHolder",))
    P.native("CrewRescue", "CrewRescueDirector", bay.L(0, 200, 300), label="Director")
    util.note(bay.name, "todo", "Rescue: set the Director's Roster and the Site's KeyItem (see Docs/Equipage)")
    bay.sign([
        "Un equipier perdu attend derriere la porte verrouillee, la cle est dans le casier tague Crew.KeyHolder.",
        "rescue.list | rescue.reset all",
    ], dy=40.0, z=420.0)


def workbench(bay):
    P = bay.P
    bay.shell()
    P.native("Upgrades", "UpgradeWorkbench", bay.L(0, 1100, 0), bay.yaw_to_hub, "Workbench",
             props={"StationName": unreal.Text("Etabli de test")})
    item_cls = util.native_class("ItemSystem", "ItemActor")
    for i, key in enumerate(("PowerCell", "Wire", "Electronics", "Scrap", "Springs", "Tape", "Lens")):
        mat = util.asset(DATA + "/Upgrades/Materials/DA_Mat_" + key)
        a = P.spawn(item_cls, bay.L(-450 + i * 150, 700, 60), label="Mat_" + key)
        if a and mat:
            util.setp(a, "Item", mat)
            util.setp(a, "StackAmount", 5)
    bay.sign([
        "Ramasser les materiaux, ouvrir l'etabli (Tab ferme). upgrade.list | upgrade.finish",
        "upgrade.give Upgrade.Flashlight.Battery | upgrade.learn Schematic.Flashlight.Shielding | upgrade.reset",
    ], dy=300.0)


def moments(bay):
    P = bay.P
    bay.shell()
    kinds = (("Meal", -450, "CrewMomentActivity_Meal"), ("Music", -150, "CrewMomentActivity_Music"),
             ("Keepsake", 150, "CrewMomentActivity_Keepsake"), ("Rest", 450, "CrewMomentActivity_Rest"))
    for name, dx, cls_name in kinds:
        a = P.native("CrewMoments", "CrewMomentSpot", bay.L(dx, 900, 0), bay.yaw_to_hub, "Spot_" + name)
        cls = getattr(unreal, cls_name, None)
        if a and cls:
            try:
                util.setp(a, "Activity", unreal.new_object(cls, outer=a))
            except Exception as exc:
                util.note(bay.name, "todo", "Spot_%s: set its Activity by hand (%s)" % (name, exc))
    bay.sign([
        "Repas (table), musique (disque), souvenir (objet perso), repos (couchette).",
        "moments.list | moments.reset all | dispatch.status (stress de l'equipage)",
    ], dy=300.0)


def creatures(bay):
    P = bay.P
    bay.shell()
    cls = util.native_class("CreatureAI", "CreatureTerritoryVolume")
    P.brush_volume(cls, bay.L(0, 750, 300), (1400, 900, 600), "Territory", props={"ZoneTag": util.tag(bay.zone)})
    # Four pens with a door each: one creature type per pen.
    for i, kind in enumerate(("Stalker", "Lightbound", "Listener", "Mimic")):
        dx = -525 + i * 350
        room(bay, dx, 650, 330, 500, "Pen" + kind)
        P.native("ShipWorld", "ShipDoor", bay.L(dx, 650, 0), 0.0, "PenDoor", props={"bAutoOpen": False, "bStartLocked": True})
        P.bp(CREATURES + "/BP_Creature_" + kind, bay.L(dx, 950, 100), bay.yaw_to_hub, kind)
    bay.sign([
        "Enclos verrouilles. Lampe sur le Lightbound : il se fige. Stalker : se cache, revient dans l'ombre.",
        "creature.Aggression 1 | creature.Pressure | creature.Signature : La Chose (ne vient plus seule)",
    ], dy=40.0, z=420.0)


def dispatch(bay):
    P = bay.P
    bay.shell()
    P.bp("/Game/20-Blueprints/BP_ShipScreen", bay.L(0, 1180, 200), bay.yaw_to_hub, "ShipScreen")
    bay.sign([
        "dispatch.status | dispatch.offer Resource.Food | dispatch.send | dispatch.skip 120 | dispatch.recall",
        "dispatch.stock Resource.Food 10 | dispatch.day | dispatch.heal | dispatch.newrun",
        "ship.gravityfail Zone.Test.Gravity major : offre 'Relancer la gravite' ; mission reussie = incident resolu",
    ], dy=400.0, z=420.0)


def drone(bay):
    """Remote operation (PR 89): a station, a spider drone, a cart, and a sealed room the drone
    reaches through a floor-level hole; the room holds a prop to grab and a battery."""
    P = bay.P
    bay.shell()
    zone = bay.zone
    rc = "/Game/20-Blueprints/RemoteOperation/"
    term = P.spawn(util.bp_class(rc + "BP_RemoteTerminal") or util.native_class("RemoteOperation", "RemoteTerminal"),
                   bay.L(-450, 200, 0), bay.yaw_to_hub, "RemoteTerminal", extra_tags=(zone,))
    if term is None:
        util.note(bay.name, "warn", "No remote terminal: run py remote_operation_setup.py first")
    P.spawn(util.bp_class(rc + "BP_SpiderDrone") or util.native_class("RemoteDrones", "SpiderDrone"),
            bay.L(-150, 300, 40), label="SpiderDrone", extra_tags=(zone,))
    P.spawn(util.bp_class(rc + "BP_RemoteCart") or util.native_class("RemoteDrones", "RemoteCart"),
            bay.L(150, 300, 40), label="RemoteCart", extra_tags=(zone,))
    controller = util.asset(DATA + "/Item/DA_Item_RemoteController")
    item = P.native("ItemSystem", "ItemActor", bay.L(-450, 400, 60), label="Controller")
    if item and controller:
        util.setp(item, "Item", controller)
    elif item:
        util.note(bay.name, "warn", "DA_Item_RemoteController missing: remote.IgnoreController 1 to test without it")
    # Sealed room: walls all around, a 40 cm hole at floor level in the front wall, the ceiling open.
    cx, cy, w, d = 250.0, 850.0, 700.0, 500.0
    P.box(bay.L(cx, cy + d / 2, 150), (w, 20, 300), "SealedBack")
    P.box(bay.L(cx - w / 2, cy, 150), (20, d, 300), "SealedLeft")
    P.box(bay.L(cx + w / 2, cy, 150), (20, d, 300), "SealedRight")
    P.box(bay.L(cx - 200, cy - d / 2, 150), (w - 400 + 20, 20, 300), "SealedFrontL")
    P.box(bay.L(cx + 220, cy - d / 2, 150), (w - 440 + 20, 20, 300), "SealedFrontR")
    P.box(bay.L(cx, cy - d / 2, 170), (60, 20, 260), "SealedFrontTop")
    P.physics_box(bay.L(cx, cy + 100, 30), (30, 30, 30), "GrabMe")
    battery = util.asset(DATA + "/Item/DA_Item_Battery")
    bat = P.native("ItemSystem", "ItemActor", bay.L(cx + 200, cy + 150, 40), label="BatteryInside")
    if bat and battery:
        util.setp(bat, "Item", battery)
    P.box(bay.L(400, 300, 100), (300, 300, 200), "ClimbBlock")
    bay.sign([
        "Prendre la manette, utiliser le poste : piloter le drone (murs, plafond, trou au ras du sol de la salle).",
        "remote.list | remote.link | remote.battery <0..1> | remote.damage <n> | remote.view | remote.IgnoreController 1",
        "ship.powercut Zone.Test.Drone : le poste s'eteint, le lien tombe | une creature au contact abime l'engin",
    ])


def nests(bay):
    """Creature nests (PR 91): two sites with a nest of their own, one free site to spread to."""
    P = bay.P
    bay.shell()
    zone = util.tag(bay.zone)
    P.brush_volume(util.native_class("CreatureAI", "CreatureTerritoryVolume"), bay.L(0, 750, 300), (1400, 900, 600),
                   "Territory", props={"ZoneTag": zone})
    for label, dx, nest, growth in (("Spores", -450, "DA_Nest_Spores", 0.5), ("Brood", 450, "DA_Nest_Couvee", 1.0),
                                    ("Free", 0, "", 0.0)):
        site = P.native("CreatureNests", "CreatureNestSite", bay.L(dx, 1000, 40), bay.yaw_to_hub, "Site" + label,
                        props={"SiteId": unreal.Name("TG_Nest_" + label), "ZoneTag": zone,
                               "StartingGrowth": growth, "CreatureSpawnOffset": unreal.Vector(150, 0, 100)})
        definition = util.asset(DATA + "/CreatureNests/" + nest) if nest else None
        if site and definition:
            util.setp(site, "StartingNest", definition)
        elif site and nest:
            util.note(bay.name, "warn", "%s missing: run py creature_nests_content.py first" % nest)
    bay.sign([
        "Gauche : spores (la lumiere et le feu les tuent). Droite : couvee mature, un Listener en sort dos tourne.",
        "nests.debug 1 | nests.grow 12 (le site du milieu se remplit) | nests.damage Zone.Test.Nests 500 Nest.Damage.Fire",
        "ship.powercut Zone.Test.Nests : x1,6 | growth.set Zone.Test.Nests 1 : x1,4 (nids et vegetation s'aident)",
        "growth.scorch Zone.Test.Nests 0.5 : bruler la zone brule ses nids",
    ], dy=30.0, z=420.0)


def growth(bay):
    """Organic growth (PR 92): a heart, a membrane in a doorway, a panel it eats, on the bay's own area."""
    P = bay.P
    bay.shell()
    tags = (bay.zone,)   # the growth reads its area from the actor tag
    folder = "/Game/20-Blueprints/Growth/"
    if util.bp_class(folder + "BP_GrowthHeart") is None:
        util.note(bay.name, "warn", "BP_Growth* missing: run py organic_growth_setup.py first (native actors have no mesh)")

    def growth_actor(name, loc, yaw, label, props=None):
        cls = util.bp_class(folder + "BP_" + name) or util.native_class("OrganicGrowth", name)
        return P.spawn(cls, loc, yaw, label, props=props, extra_tags=tags)

    growth_actor("GrowthHeart", bay.L(-450, 900, 0), bay.yaw_to_hub, "Heart",
                 {"HeartId": unreal.Name("TG_Heart")})
    # Two walls across the middle and right of the bay: a doorway for the membrane, a hole behind a panel.
    room(bay, 50, 700, 500, 400, "MembraneRoom")
    growth_actor("GrowthObstruction", bay.L(50, 690, 0), bay.yaw_to_hub, "Membrane")
    P.box(bay.L(350, 700, 150), (100, 20, 300), "BreachWallL")
    P.box(bay.L(610, 700, 150), (180, 20, 300), "BreachWallR")
    P.box(bay.L(460, 700, 210), (120, 20, 180), "BreachWallTop")
    growth_actor("GrowthBreach", bay.L(460, 690, 0), bay.yaw_to_hub, "Breach",
                 {"BreachId": unreal.Name("TG_Breach")})
    bay.sign([
        "growth.set Zone.Test.Growth 0.1 (coeur) | 0.35 (la membrane pousse) | 0.55 (elle bloque, le panneau cede)",
        "Rester dans la porte pendant qu'elle pousse : elle ne durcit qu'une fois la place libre.",
        "Chalumeau (T) : brule. Couteau : coupe. Balles : presque rien. growth.advance 13 : ca repousse.",
        "0.55 et plus : incident + offre Dispatch 'Bruler la vegetation'. growth.list | growth.scorch Zone.Test.Growth 0.5",
    ], dy=30.0, z=420.0)


def farm(bay):
    """The greenhouse: its pumps and three of its six beds, in the real zone (the only farm of the settings)."""
    P = bay.P
    bay.shell()
    zone = util.tag("Zone.Food.Hydroponics")
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    cone = unreal.load_asset("/Engine/BasicShapes/Cone")

    def dress(actor, field, mesh, scale):
        part = actor.get_editor_property(util.pythonize(field)) if actor else None
        if part and mesh:
            util.setp(part, "static_mesh", mesh)
            util.setp(part, "relative_scale3d", unreal.Vector(*scale))

    panel = P.native("Hydroponics", "HydroponicControlPanel", bay.L(-550, 700, 60), bay.yaw_to_hub, "Pumps", props={"Zone": zone})
    dress(panel, "Mesh", cube, (0.4, 0.8, 1.2))
    for index, dx in enumerate((-200, 150, 500)):
        bed = P.native("Hydroponics", "HydroponicBed", bay.L(dx, 850, 40), bay.yaw_to_hub, "Bed%d" % index,
                       props={"Zone": zone, "BedIndex": index})
        dress(bed, "Tray", cube, (1.0, 2.0, 0.8))
        dress(bed, "Plants", cone, (0.6, 0.35, 0.8))
    P.native("ShipWorld", "ShipPointLamp", bay.L(0, 500, 360), label="FarmLamp", props={"ZoneType": zone})
    bay.sign([
        "Pupitre : relancer (20 s, bruyant). hydro.list | hydro.advance 16 : ca pousse | hydro.ripen : tout est mur, recolter",
        "ship.powercut Zone.Food.Hydroponics : rampes et pompes s'arretent. growth.set Zone.Food.Hydroponics 0.6 : les plants sont malades",
        "hydro.advance 60 dans le noir : morts, les arracher. Compost dans le sac : le verser au pupitre, sinon il change la culture",
        "food.status | food.rations 2 | food.hunger 0.8 : l'equipage a faim | food.spoil 3 : le frais tourne",
    ], dy=30.0, z=420.0)


def stealth(bay):
    """A locker, the space under a table, cans, a bottle, a grating, and a Listener behind a door."""
    P = bay.P
    bay.shell()
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    # The locker is made of boxes: a scaled Body would scale the spot with it.
    for dx, size in ((-545, (10, 90, 210)), (-455, (10, 90, 210))):
        P.box(bay.L(dx, 1100, 105), size, "LockerSide")
    locker = P.native("Stealth", "HidingSpot", bay.L(-500, 1095, 0), bay.yaw_to_hub, "Locker")
    door = locker.get_editor_property("door") if locker else None
    if door and cube:
        util.setp(door, "static_mesh", cube)
        util.setp(door, "relative_location", unreal.Vector(50, 0, 105))
        util.setp(door, "relative_scale3d", unreal.Vector(0.03, 0.8, 2.1))
    P.box(bay.L(-150, 1100, 100), (200, 100, 8), "TableTop")
    table = P.native("Stealth", "HidingSpot", bay.L(-150, 1100, 0), bay.yaw_to_hub, "UnderTable")
    under = util.component(table, "HidingSpotComponent")
    if under:
        util.setp(under, "bHidesLight", False)
        # The eyes stay 60 above the spot: just under the table top.
        util.setp(under, "relative_location", unreal.Vector(0, 0, 30))
        util.setp(under, "box_extent", unreal.Vector(55, 100, 30))
    for index in range(3):
        P.native("Stealth", "ThrowableProp", bay.L(-650 + index * 25, 500, 10), label="Can%d" % index)
    bottle = P.native("Stealth", "ThrowableProp", bay.L(-560, 500, 10), label="Bottle")
    if bottle:
        kind = bottle.get_editor_property("kind")
        util.setp(kind, "bBreaks", True)
        util.setp(kind, "display_name", unreal.Text("bouteille"))
        util.setp(bottle, "kind", kind)
    P.native("Stealth", "NoiseSurfaceVolume", bay.L(-300, 300, 50), label="Grating", scale=(2.0, 1.0, 1.0))
    P.box(bay.L(-300, 300, 1), (400, 200, 2), "GratingFloor")
    room(bay, 450, 650, 450, 500, "Den")
    P.native("ShipWorld", "ShipDoor", bay.L(450, 650, 0), 0.0, "DenDoor", props={"bAutoOpen": False})
    P.bp(CREATURES + "/BP_Creature_Listener", bay.L(450, 950, 100), bay.yaw_to_hub, "Listener")
    bay.sign([
        "Ouvrir la porte accroupi (lente, discrete) ou debout. creature.Debug 1 : ce que l'Ecouteur entend.",
        "Lancer (C) une boite : il va la voir. Se cacher (casier, table), retenir son souffle (A) quand il ecoute.",
        "Lampe : tamiser (W), dynamo (B). Sous la table, la lampe allumee vous trahit ; dans le casier, non.",
        "stealth.status | stealth.carry | ship.powercut Zone.Test.Stealth : plus de ronron, tout s'entend",
    ], dy=30.0, z=420.0)


def apex(bay):
    """La Veilleuse, the signature creature: a decoy lamp, a dark room to hide in, lamps for her to drink."""
    P = bay.P
    bay.shell()
    if util.asset("/Game/30-Game_Settings/Data/ApexCreature/DA_Apex_Veilleuse") is None:
        util.note(bay.name, "warn", "DA_Apex_Veilleuse missing: run py apex_creature_setup.py first (she cannot appear)")
    for dx in (-450, 450):
        P.native("ShipWorld", "ShipPointLamp", bay.L(dx, 350, 360), label="DrinkLamp", props={"ZoneType": util.tag(bay.zone)})
    P.native("ApexCreature", "ApexLureLamp", bay.L(-500, 850, 60), bay.yaw_to_hub, "WorkLamp")
    room(bay, 350, 650, 450, 500, "DarkRoom")
    P.box(bay.L(350, 900, 310), (450, 500, 20), "DarkRoomRoof")
    bay.sign([
        "apex.near : les lampes montent (30 s), puis elle arrive par le couloir. apex.show : tout de suite. apex.debug 1",
        "Lampe allumee : elle vient. Eteinte, dans la piece noire : elle tatonne puis s'en va. Baladeuse : leurre (interagir).",
        "ship.powercut Zone.Test.Apex : affamee, elle part en 30 s | ship.powerrestore Zone.Test.Apex",
        "apex.leave | apex.wake (visite normale) | apex.status | lightsense.Debug 1",
    ], dy=30.0, z=420.0)


def weapons(bay):
    P = bay.P
    bay.shell()
    item_cls = util.native_class("ItemSystem", "ItemActor")
    kinds = ("KitchenKnife", "Crowbar", "HullWrench", "SecurityBaton", "FireAxe", "ServicePistol", "CaptainRevolver",
             "SecuritySMG", "PumpShotgun", "NailGun", "FlareGun", "PlasmaCutter", "ChargeLauncher")
    for i, key in enumerate(kinds):
        item = util.asset(DATA + "/Item/Weapons/DA_Item_" + key)
        a = P.spawn(item_cls, bay.L(-600 + i * 100, 420, 60), label=key)
        if a and item:
            util.setp(a, "Item", item)
            util.setp(a, "StackAmount", 1)
    for i, (key, count) in enumerate((("Pistol", 24), ("Shells", 8), ("Nails", 40), ("Flares", 3), ("Charges", 2), ("Plasma", 6))):
        item = util.asset(DATA + "/Item/Ammo/DA_Ammo_" + key)
        a = P.spawn(item_cls, bay.L(-500 + i * 200, 620, 60), label="Ammo_" + key)
        if a and item:
            util.setp(a, "Item", item)
            util.setp(a, "StackAmount", count)
    rack = P.native("DispatchWeaponsBridge", "DispatchArmoryRack", bay.L(550, 1100, 120), bay.yaw_to_hub, "ArmoryRack")
    crate = P.native("DispatchInventoryBridge", "DispatchSupplyLocker", bay.L(300, 1100, 40), bay.yaw_to_hub, "RoundsCrate",
                     props={"Item": util.asset(DATA + "/Item/Ammo/DA_Ammo_Pistol")})
    for actor, scale in ((rack, (0.2, 1.6, 0.9)), (crate, (0.5, 0.8, 0.5))):
        mesh = actor.get_editor_property("mesh") if actor else None
        if mesh:
            mesh.set_static_mesh(P.cube)
            mesh.set_editor_property("relative_scale3d", unreal.Vector(*scale))
    # A target that stays still: a frozen creature under a lamp (bullets glance off, the wrench shatters it).
    P.bp(CREATURES + "/BP_Creature_Lightbound", bay.L(-450, 1000, 100), bay.yaw_to_hub, "Target")
    P.light(bay.L(-450, 900, 350), 40.0, 700.0)
    bay.sign([
        "Deux armes a la fois. Clic : tirer | R : recharger, desenrayer | molette : changer | H : ranger | J : poser",
        "weapons.list | weapons.wear 0.2 : abimer l'arme en main | weapons.patch 35 : rafistoler | weapons.patch : reviser",
        "Ratelier a droite : arme en main = la laisser a l'equipage, mains vides = reprendre la meilleure.",
        "Sous la lampe, le Fige est de pierre : les balles glissent, la cle de coque le brise.",
    ], dy=60.0, z=420.0)


def placeholder(bay):
    bay.shell()
    bay.sign(["Baie reservee : sera remplie quand la PR correspondante sera integree."])
