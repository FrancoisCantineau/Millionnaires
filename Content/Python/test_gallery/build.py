"""Test gallery: one ugly but complete level to try every system of the game, bay by bay.

A long hub corridor with bays on both sides. Each bay = one system: its actors, a light on its own
zone (Zone.Test.<Bay>, so power cuts and incidents can target it), a sign with what to check and the
console commands to drive it. Built from engine cubes only: no pack needed. Rebuild at will (every
actor it places is tagged TestGallery and wiped first).

Editor console:   py tg_build.py            (rebuild and save)
                  py tg_build.py --nosave   (rebuild only)
Run the content scripts first (creatures, dispatch, service, sabotage, upgrades, onboarding, weather,
zero gravity, crew moments, deck map, metro, nests, organic growth, traversal moves): the bays use their assets and say so in the report when one is
missing. Report: Saved/TestGallery/report.txt. Plan and checks: Docs/TestGallery/README.md.
"""
import os

import unreal

from . import util
from . import bays_world
from . import bays_systems

LEVEL = "/Game/40-Levels/Test/L_TestGallery"
PLAYER_BP = "/Game/20-Blueprints/Player/BP_MillionnairePlayerBase"

BAY_W = 1400.0      # along the hub (X)
BAY_D = 1200.0      # depth away from the hub
BAY_GAP = 200.0     # wall between two bays
HUB_HALF = 500.0    # hub half width (Y)
HEIGHT = 600.0
WALL = 30.0


class Bay(object):
    """Local frame of one bay: x along the hub, y = depth away from it, z up."""

    def __init__(self, P, name, title, index, side):
        self.P = P
        self.name = name
        self.title = title
        self.side = side                                   # +1 north (+Y), -1 south
        self.x0 = index * (BAY_W + BAY_GAP) + BAY_W * 0.5  # centre of the bay along X
        self.y0 = side * HUB_HALF                          # its open front
        self.zone = "Zone.Test." + name

    def L(self, dx, dy, z=0.0):
        """World location of a local point (dx along the hub, dy into the bay)."""
        return (self.x0 + dx, self.y0 + self.side * dy, z)

    @property
    def yaw_to_hub(self):
        """Yaw of an actor whose front (+X) faces the hub."""
        return -90.0 if self.side > 0 else 90.0

    @property
    def yaw_to_back(self):
        return 90.0 if self.side > 0 else -90.0

    def shell(self, dark=False, lamp_candelas=10.0):
        """Back wall, side walls, sign, light (on the bay's zone, unless dark)."""
        P = self.P
        half = BAY_W * 0.5
        P.box(self.L(0, BAY_D + WALL * 0.5, HEIGHT * 0.5), (BAY_W + 2 * WALL, WALL, HEIGHT), "BackWall")
        for s in (-1, 1):
            P.box(self.L(s * (half + WALL * 0.5), BAY_D * 0.5, HEIGHT * 0.5), (WALL, BAY_D, HEIGHT), "SideWall")
        # Sign on the hub side, readable from the corridor.
        P.label(self.L(-half + 260, -20, 420), self.title, yaw=self.yaw_to_hub, size=40.0)
        if not dark:
            lamp = P.native("ShipWorld", "ShipPointLamp", self.L(0, BAY_D * 0.5, HEIGHT - 40), label="Lamp",
                            props={"ZoneType": util.tag(self.zone)})
            if lamp is None:
                P.light(self.L(0, BAY_D * 0.5, HEIGHT - 40), lamp_candelas)
        P.native("ZoneResources", "ZoneVolume", self.L(0, BAY_D * 0.5, HEIGHT * 0.5), label="Zone",
                 scale=(BAY_W / 200.0, BAY_D / 200.0, HEIGHT / 200.0), props={"ZoneTag": util.tag(self.zone)})

    def sign(self, lines, dy=60.0, z=230.0):
        """What to check and the console commands, on the back wall."""
        self.P.label(self.L(0, BAY_D - dy, z), "\n".join(lines), yaw=self.yaw_to_hub, size=16.0,
                     color=(0.85, 0.95, 1.0))


# name, title (sign), builder. Order = left to right, north then south.
NORTH = [
    ("Hub", "ACCUEIL", bays_world.hub),
    ("Light", "LUMIERE ET LAMPE", bays_world.light),
    ("Power", "COURANT, ALARMES, INCIDENTS", bays_world.power),
    ("Doors", "PORTES ET ACCES", bays_world.doors),
    ("Passages", "ASCENSEUR, CLOISON, GRILLE, VIDE-ORDURES", bays_world.passages),
    ("Traversal", "ECHELLE, CONDUIT, SAUTS", bays_world.traversal),
    ("Gravity", "GRAVITE INSTABLE", bays_world.gravity),
    ("Weather", "METEO DE SATURNE", bays_world.weather),
    ("Metro", "METRO", bays_world.metro),
    ("Mission", "MISSION ET RETOUR", bays_world.mission),
    ("Infirmary", "INFIRMERIE ET RELAIS D'EQUIPAGE", bays_world.infirmary),
    ("Terminals", "TERMINAUX RETRO", bays_world.terminals),
    ("Nests", "NIDS DE CREATURES", bays_systems.nests),
    ("Repair", "MISSIONS QUI S'ENCHAINENT", bays_world.repair),
    ("Shortcuts", "RACCOURCIS A OUVRIR", bays_world.shortcuts),
    ("Story", "HISTOIRE DU VAISSEAU", bays_world.story),
]
SOUTH = [
    ("Loot", "CASIERS ET LOOT", bays_systems.loot),
    ("Shop", "MAGASIN (VITRINE A BRAS)", bays_systems.shop),
    ("Service", "AUTOMATES ET DISTRIBUTEURS", bays_systems.service),
    ("Intercom", "INTERPHONE ET MIMIQUE", bays_systems.intercom),
    ("Survivors", "SURVIVANTS BARRICADES", bays_systems.survivors),
    ("Sabotage", "SABOTAGE ET ENQUETE", bays_systems.sabotage),
    ("Rescue", "EQUIPIER PERDU (SALLE A CLE)", bays_systems.rescue),
    ("Workbench", "ETABLI ET AMELIORATIONS", bays_systems.workbench),
    ("Moments", "MOMENTS D'EQUIPAGE", bays_systems.moments),
    ("Creatures", "CREATURES (ENCLOS)", bays_systems.creatures),
    ("Dispatch", "DISPATCH ET CARTE DU VAISSEAU", bays_systems.dispatch),
    ("Drone", "DRONE TELEPILOTE", bays_systems.drone),
    ("Growth", "VAISSEAU ORGANIQUE", bays_systems.growth),
    ("Apex", "LA VEILLEUSE (CREATURE SIGNATURE)", bays_systems.apex),
    ("Farm", "SERRE ET VIVRES", bays_systems.farm),
    ("Weapons", "ARMES, USURE ET RATELIER", bays_systems.weapons),
    ("Stealth", "DISCRETION", bays_systems.stealth),
]


def hub_corridor(P, count):
    P.at("Hub")
    length = count * (BAY_W + BAY_GAP)
    P.box((length * 0.5, 0, -10), (length + 2000, 2 * (HUB_HALF + BAY_D) + 400, 20), "Floor")
    P.box((length * 0.5, 0, HEIGHT + 10), (length + 2000, 2 * (HUB_HALF + BAY_D) + 400, 20), "Ceiling")
    for x in (-BAY_GAP * 0.5, length - BAY_GAP * 0.5):
        P.box((x, 0, HEIGHT * 0.5), (WALL, 2 * (HUB_HALF + BAY_D), HEIGHT), "EndWall")
    for i in range(count):
        P.light((i * (BAY_W + BAY_GAP) + BAY_W * 0.5, 0, HEIGHT - 60), intensity=6.0, radius=1400.0)
    P.native("ShipWorld", "ShipAlarm", (length * 0.5, 0, HEIGHT - 30), label="HubAlarm",
             props={"Zone": util.tag("Zone.Test")})


def world_settings(world):
    settings = world.get_world_settings()
    gm = util.bp_class("/Game/30-Game_Settings/BP_ShooterGameModeTest")
    if gm:
        util.setp(settings, "default_game_mode", gm)
    util.note("Hub", "todo", "World Settings: check that the GameMode spawns BP_MillionnairePlayerBase "
              "(project default is still BP_ShooterGameModeTest).")


def open_level():
    eal = unreal.EditorAssetLibrary
    if eal.does_asset_exist(LEVEL):
        unreal.EditorLoadingAndSavingUtils.load_map(LEVEL)
        return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    unreal.EditorLoadingAndSavingUtils.save_map(world, LEVEL)
    return world


def run(save=True):
    util.report.clear()
    world = open_level()
    P = util.Placer()
    util.log("Removed %d old actor(s)." % P.clear())

    count = max(len(NORTH), len(SOUTH))
    hub_corridor(P, count)
    for side, row in ((1, NORTH), (-1, SOUTH)):
        for index, (name, title, builder) in enumerate(row):
            P.at(name)
            bay = Bay(P, name, title, index, side)
            try:
                builder(bay)
                util.note(name, "ok", "built")
            except Exception as exc:  # one bay failing must not stop the others
                util.note(name, "warn", "builder failed: %s" % exc)
        for index in range(len(row), count):    # one side has fewer bays: close the front
            P.at("Hub")
            bay = Bay(P, "Hub", "", index, side)
            P.box(bay.L(0, WALL * 0.5, HEIGHT * 0.5), (BAY_W + BAY_GAP, WALL, HEIGHT), "NoBay")
    world_settings(world)

    util.log("Placed %d actor(s)." % P.count)
    util.write_report(os.path.join(unreal.Paths.project_saved_dir(), "TestGallery"))
    if save:
        unreal.EditorLoadingAndSavingUtils.save_map(world, LEVEL)
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
        util.log("Saved %s" % LEVEL)
    return P.count
