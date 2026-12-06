"""Crew quarters zone (L_Quarters): central shaft over three decks, two cabin wings per deck,
service stairwell, observation lounge, south exit. See Docs/Quarters/plan-zone-quartiers.md.

Layout (cm, X east, Y north, deck floors at z = 0 / 450 / 900):
  Hub          x, y in [-800, 800]; deck 1 full floor (common room), decks 2-3 ring walkway
               around a 10 x 10 m void; two elevators behind the north wall at x = -300 / +300.
  Wings        corridors 4 m wide from x = +-800 to +-4000, 6 cabins per side (Door_B doors,
               numbers 101-124 / 201-224 / 301-324), a quarter of them open and lived in.
  Ends         deck 1: infirmary (east), laundry / tech room (west); deck 3: observation lounge
               (west, big window on the planet), locked maintenance door (east).
  Stairwell    x in [-800, -200], y in [-1800, -840], switchback flights, own emergency circuit.
  South exit   deck 1, round hatch in the hub's south wall, airlock vestibule behind it.

Lights are AShipSpotLamp / AShipPointLamp (ALightBase): ZoneType Zone.Quarter.DeckN (walkways and
wings of deck N), Zone.Quarter.Hub (shaft top light, elevators), Zone.Quarter.Stairs.
"""
import math
import random

import unreal

from . import configs, dressing, kit, pieces

LEVEL = "/Game/Millionnaires/Maps/Quarters/L_Quarters"
GAME_MODE = "/Game/Millionnaires/Core/BP_MillionaireGM"

DZ = [0.0, 450.0, 900.0]
DECK_H = 450.0
TOP = 1350.0
CH = 300.0          # corridor / cabin height
HUB = 800.0
VOID = 500.0
WING_END = 4000.0
CORR = 200.0        # corridor half width
SLOT0 = 1000.0
SLOT = 500.0
CABIN_DEPTH = 460.0
ELEVATORS_X = (-300.0, 300.0)
ELEV_Y = 840.0
STAIR_X = (-800.0, -200.0)
STAIR_Y = (-1800.0, -840.0)
EXIT_X = 250.0

LOUNGE_GLASS = "MI_Glass_02_Command_Center"   # with reflections, unlike the other windows
PLANET_C = (-84841.0, -10000.0, -29000.0)
PLANET_R = 40000.0
STAR_LAMP = (-64841.0, 65000.0, 16000.0)        # 89 km from the lounge window, outside its radius
STAR_RADIUS = 82000.0
STAR_INTENSITY = 3.5e8
SKY_SCALE = 4000.0                              # engine sphere (r = 50) -> 200 km, around the planet

EXPOSURE_BIAS = -1.5
INDIRECT = 0.55
SEED = 7


def zone(k):
    return "Zone.Quarter.Deck%d" % k


class Quarters(object):
    def __init__(self):
        self.P = kit.Placer()
        self.rng = random.Random(SEED)
        self.cfg = configs.ensure()
        self.lamp_count = 0
        self.stats = {"lamps": 0, "flicker": 0, "shadowed": 0, "emergency": 0, "doors": 0, "open_cabins": 0}
        self.open_cabins = []
        self.dress = dressing.Dresser(self)

    # ------------------------------------------------------------------
    # Lamps (one place decides flicker / shadows so the ratios hold)
    # ------------------------------------------------------------------

    def lamp(self, loc, k, kind="spot", flicker=None, shadows=None, zone_name=None, **kw):
        self.lamp_count += 1
        if flicker is None:
            flicker = self.rng.random() < 0.12
        if shadows is None:
            shadows = (self.lamp_count % 3 == 0)
        cfg = self.cfg["flicker"] if flicker else self.cfg["steady"]
        zn = zone_name or zone(k)
        fl = k if zn.startswith("Zone.Quarter.Deck") else -1
        if kind == "spot":
            a = pieces.spot_lamp(self.P, loc, zn, fl, cfg, shadows=shadows, **kw)
        else:
            a = pieces.point_lamp(self.P, loc, zn, fl, cfg, shadows=shadows, **kw)
        self.stats["lamps"] += 1
        self.stats["flicker"] += int(flicker)
        self.stats["shadowed"] += int(shadows)
        return a

    def emergency(self, loc, k, zone_name=None, yaw=0.0):
        zn = zone_name or zone(k)
        fl = k if zn.startswith("Zone.Quarter.Deck") or zn == "Zone.Quarter.Stairs" else -1
        a = pieces.point_lamp(self.P, loc, zn, fl, self.cfg["emergency"], intensity=0.0, radius=900.0,
                              start_on=False, color=(255, 8, 0), label="Emergency", yaw=yaw)
        self.stats["emergency"] += 1
        return a

    # ------------------------------------------------------------------
    # Hub
    # ------------------------------------------------------------------

    def hub(self):
        P = self.P
        for k in (1, 2, 3):
            z = DZ[k - 1]
            P.at("Hub/Deck%d" % k)
            if k == 1:
                pieces.floor(P, -HUB, HUB, -HUB, HUB, z)
            else:
                pieces.floor(P, -HUB, HUB, VOID, HUB, z)
                pieces.floor(P, -HUB, HUB, -HUB, -VOID, z)
                pieces.floor(P, -HUB, -VOID, -VOID, VOID, z)
                pieces.floor(P, VOID, HUB, -VOID, VOID, z)
                self.railings(z)
            for ex in ELEVATORS_X:   # thresholds in front of the cabins
                pieces.floor(P, ex - 110, ex + 110, HUB, ELEV_Y + 20, z, label="Threshold")
            # Walls, one deck high each.
            north = [{"s0": ex - 100, "s1": ex + 100, "kind": "gap", "top": 240.0} for ex in ELEVATORS_X]
            south = [{"s0": -700.0, "s1": -300.0, "kind": "frame"}]
            if k == 1:
                south.append({"s0": EXIT_X - 195, "s1": EXIT_X + 195, "kind": "gap", "top": 405.0})
            side = [{"s0": -CORR, "s1": CORR, "kind": "frame"}]
            ins = dressing.Dresser.hub_inserts(k)
            pieces.wall(P, "x", HUB, -HUB, HUB, z, DECK_H, -1, north + ins["n"], "HubWall")
            pieces.wall(P, "x", -HUB, -HUB, HUB, z, DECK_H, +1, south + ins["s"], "HubWall")
            pieces.wall(P, "y", HUB, -HUB, HUB, z, DECK_H, -1, side + ins["e"], "HubWall")
            pieces.wall(P, "y", -HUB, -HUB, HUB, z, DECK_H, +1, side + ins["w"], "HubWall")
            P.at("Hub/Deck%d/Doors" % k)
            pieces.door(P, "y", HUB, 0.0, z, -1, "cabin", zone(k), k, power="FORCE_OPEN", label="WingDoorE")
            pieces.door(P, "y", -HUB, 0.0, z, +1, "cabin", zone(k), k, power="FORCE_OPEN", label="WingDoorW")
            pieces.door(P, "x", -HUB, -500.0, z, +1, "cabin", "Zone.Quarter.Stairs", k, power="FORCE_OPEN", label="StairDoor")
            self.stats["doors"] += 3
            if k == 1:
                pieces.door(P, "x", -HUB, EXIT_X, z, +1, "hatch", zone(1), 1, power="FREEZE", label="SouthExit")
                self.stats["doors"] += 1
            # Lamps hanging under the next floor around the void.
            P.at("Hub/Deck%d/Lights" % k)
            ceil = z + DECK_H - 10.0 if k < 3 else TOP
            for (x, y) in ((650, 0), (-650, 0), (0, 650), (0, -650), (650, 650), (-650, 650), (650, -650), (-650, -650)):
                self.lamp((x, y, ceil), k, intensity=150.0, radius=800.0, temp=4600.0, outer=62.0, yaw=0.0 if x else 90.0)
            for (x, y, yaw) in ((790, 520, 180), (-790, 520, 0), (790, -520, 180), (-790, -520, 0)):
                self.emergency((x, y, z + 300.0), k, yaw=yaw)
            for ex in ELEVATORS_X:   # small cold light over each landing door
                self.lamp((ex, HUB - 12.0, z + 265.0), k, kind="point", flicker=False, shadows=False,
                          intensity=12.0, radius=260.0, temp=9000.0, zone_name="Zone.Quarter.Hub")
            self.hub_dressing(k, z)
            self.dress.hub(k, z, HUB, DECK_H, EXIT_X)
            if k == 1:
                self.dress.hub_life(z, HUB)
        P.at("Hub/Top")
        pieces.floor(P, -HUB, HUB, -HUB, HUB, TOP, ceiling=True)
        self.lamp((0.0, 0.0, TOP), 0, flicker=False, shadows=True, zone_name="Zone.Quarter.Hub",
                  intensity=650.0, radius=2200.0, temp=4300.0, outer=36.0, mesh_scale=1.5)

    def railings(self, z):
        P = self.P
        # Glass railings along the void edges, 3 x 300 + 1 x 100 per side; hidden blockers behind.
        for side in ("n", "s", "e", "w"):
            for i, (length, mesh) in enumerate(((300, "SM_Platform_Railing_Extension_A"), (300, "SM_Platform_Railing_Extension_A"),
                                                (300, "SM_Platform_Railing_Extension_A"), (100, "SM_Platform_Railing_Extension_B"))):
                start = -VOID + sum((300, 300, 300, 100)[:i])
                if side == "n":
                    r = P.mesh(mesh, (start, VOID - 10.0, z), 0.0, label="Railing")
                elif side == "s":
                    r = P.mesh(mesh, (start + length, -VOID + 10.0, z), 180.0, label="Railing")
                elif side == "e":
                    r = P.mesh(mesh, (VOID - 10.0, start + length, z), -90.0, label="Railing")
                else:
                    r = P.mesh(mesh, (-VOID + 10.0, start, z), 90.0, label="Railing")
                if r:
                    r.static_mesh_component.set_material(0, kit.asset("MI_Glass_02_Command_Center_Low_Reflections"))
        for (axis, fixed, n) in (("x", VOID, -1), ("x", -VOID, +1), ("y", VOID, -1), ("y", -VOID, +1)):
            for a in pieces.strip(P, axis, fixed, -VOID, VOID, z, 130.0, n, label="RailBlock"):
                a.static_mesh_component.set_editor_property("visible", False)
                a.set_actor_hidden_in_game(True)

    def hub_dressing(self, k, z):
        P = self.P.at("Hub/Deck%d/Props" % k)
        if k == 1:
            # The tree in the middle of the common room, under the shaft.
            P.mesh("SM_Planter_C", (0.0, 0.0, z), 0.0, (1.3, 1.3, 1.0))
            P.mesh("SM_Tree_A", (0.0, 0.0, z + 60.0), 30.0, (0.9, 0.9, 0.9), collision=False)
            for (x, y) in ((-150, -150), (150, 150), (-150, 150), (150, -150)):
                P.mesh("SM_Grass_C", (x * 0.8, y * 0.8, z + 95.0), self.rng.uniform(0, 360), collision=False, cull=2500.0)
            # Refectory (west): four tables with chairs.
            for tx in (-640.0, -400.0):
                for ty in (380.0, -380.0):
                    self.table(tx, ty, z)
            P.mesh("SM_Table_C", (-740.0, 730.0, z), 0.0, label="Counter")
            for i in range(4):
                P.mesh("SM_Cup_A", (-700.0 + i * 70.0 + self.rng.uniform(-10, 10), 730.0, z + 121.0), 0.0, collision=False, cull=2000.0)
            # Lounge (north, facing the big screen between the elevators).
            P.mesh("SM_Sofa_A", (0.0, 470.0, z), 0.0, label="Sofa")
            P.mesh("SM_Recliner_A", (-520.0, 520.0, z), 200.0)
            P.mesh("SM_Recliner_A", (520.0, 520.0, z), 160.0)
            P.mesh("SM_Table_B", (0.0, 600.0, z + 40.0), 0.0, (0.6, 0.6, 1.0))
            P.mesh("SM_Table_B_Leg", (0.0, 600.0, z), 0.0)
            # East side: lounge corner, plants, crates near the exit.
            for (x, y) in ((690.0, 690.0), (-690.0, 690.0), (690.0, -400.0)):
                P.mesh("SM_Planter_E", (x, y, z), 0.0)
                P.mesh("SM_Tropical_Plant_A", (x, y, z + 50.0), self.rng.uniform(0, 360), (0.7, 0.7, 0.7), collision=False)
            P.mesh("SM_Sofa_A", (600.0, -620.0, z), 90.0)
            for (x, y, m) in ((700.0, -700.0, "SM_Crate_A"), (630.0, -720.0, "SM_Crate_B"), (690.0, -640.0, "SM_Crate_C_Open")):
                P.mesh(m, (x, y, z), self.rng.uniform(-15, 15), cull=4000.0)
        else:
            for (x, y, yaw) in ((-650.0, 730.0, 0.0), (650.0, -730.0, 180.0)):
                P.mesh("SM_Bench_A", (x - 115.0, y, z), yaw)
            P.mesh("SM_Planter_E", (690.0, 690.0, z), 0.0)
            P.mesh("SM_Tropical_Plant_B", (690.0, 690.0, z + 55.0), 0.0, collision=False)
            P.mesh("SM_Crate_B", (-700.0, -700.0, z), 12.0, cull=4000.0)

    def table(self, x, y, z):
        P = self.P
        P.mesh("SM_Table_B_Leg", (x - 60.0, y, z), 0.0, cull=4000.0)
        P.mesh("SM_Table_B_Leg", (x + 60.0, y, z), 0.0, cull=4000.0)
        P.mesh("SM_Table_B_Base", (x, y, z + 72.0), 0.0, (1.0, 1.0, 0.6), cull=4000.0)
        P.mesh("SM_Table_B", (x, y, z + 72.0), 0.0)
        for (dx, dy, yaw) in ((-45, -70, 90), (45, -70, 90), (-45, 70, -90), (45, 70, -90)):
            if self.rng.random() < 0.85:
                P.mesh("SM_Chair_B", (x + dx, y + dy, z), yaw + self.rng.uniform(-20, 20), cull=4000.0)
        if self.rng.random() < 0.7:
            P.mesh("SM_Cup_A", (x + self.rng.uniform(-60, 60), y + self.rng.uniform(-20, 20), z + 77.0), 0.0, collision=False, cull=1500.0)
        if self.rng.random() < 0.5:
            P.mesh("SM_Paper_Stack_A", (x + self.rng.uniform(-50, 50), y, z + 77.0), self.rng.uniform(0, 90), collision=False, cull=1500.0)

    # ------------------------------------------------------------------
    # Elevators
    # ------------------------------------------------------------------

    def elevators(self):
        P = self.P
        for i, ex in enumerate(ELEVATORS_X):
            P.at("Elevators/E%d" % (i + 1))
            doors = []
            for k in (1, 2, 3):
                d = pieces.door(P, "x", HUB, ex, DZ[k - 1], -1, "elevator", "", -1, auto=False, power="FREEZE",
                                label="Landing%d" % k)
                doors.append(d)
                self.stats["doors"] += 1
            e = P.spawn(unreal.ShipElevator, (ex, ELEV_Y, 0.0), 180.0, "Elevator")
            e.get_editor_property("cabin_mesh").set_static_mesh(kit.asset("SM_Elevator"))
            stops = []
            for k, d in zip((1, 2, 3), doors):
                s = unreal.ShipElevatorStop()
                s.set_editor_property("height", DZ[k - 1])
                s.set_editor_property("display_name", "Pont %d" % k)
                s.set_editor_property("landing_door", d)
                stops.append(s)
            e.set_editor_property("stops", stops)
            e.set_editor_property("zone_type", kit.tag("Zone.Quarter.Hub"))
            e.set_editor_property("floor", -1)
            # Shaft: walls around the cabin over the full height, roof at the top.
            P.at("Elevators/E%d/Shaft" % (i + 1))
            for k in (1, 2, 3):
                pieces.room_walls(P, ex - 215.0, ex + 215.0, ELEV_Y, ELEV_Y + 410.0, DZ[k - 1], DECK_H, skip=("s",), label="Shaft")
            pieces.floor(P, ex - 215.0, ex + 215.0, ELEV_Y, ELEV_Y + 410.0, TOP, ceiling=True)
            pieces.floor(P, ex - 215.0, ex + 215.0, ELEV_Y, ELEV_Y + 410.0, -15.0, label="Pit")

    # ------------------------------------------------------------------
    # Stairwell
    # ------------------------------------------------------------------

    def stairs(self):
        P = self.P
        x0, x1 = STAIR_X
        y0, y1 = STAIR_Y
        landing = -1000.0
        half = -1580.0
        for k in (1, 2, 3):
            z = DZ[k - 1]
            P.at("Stairs/Deck%d" % k)
            pieces.room_walls(P, x0, x1, y0, y1 - 1.0, z, DECK_H,
                              cuts={"n": [{"s0": -700.0, "s1": -300.0, "kind": "gap", "top": 300.0}]}, label="StairWall")
            if k == 1:
                pieces.floor(P, x0, x1, y0, y1, z)
            else:
                pieces.floor(P, x0, x1, landing, y1, z, label="Landing")
            # Divider between the two flights.
            pieces.strip(P, "y", -480.0, half, landing, z, DECK_H, +1, label="Divider")
            pieces.strip(P, "y", -520.0, half, landing, z, DECK_H, -1, label="Divider")
            self.lamp_stairs((x1 - 10.0, -920.0, z + 270.0), k, yaw=180.0)
            if k < 3:
                self.lamp_stairs((x0 + 10.0, -1250.0, z + 200.0), k, yaw=0.0)
            if k < 3:
                pieces.floor(P, x0, x1, y0, half, z + 225.0, label="HalfLanding")
                pieces.flight(P, -660.0, landing, z, 225.0, -1, width=280.0)
                pieces.flight(P, -340.0, half, z + 225.0, 225.0, +1, width=280.0)
                self.lamp_stairs((-500.0, y0 + 10.0, z + 225.0 + 250.0), k, yaw=90.0)
        P.at("Stairs/Top")
        pieces.floor(P, x0, x1, y0, y1, TOP, ceiling=True)

    def lamp_stairs(self, loc, k, yaw=0.0):
        pieces.point_lamp(self.P, loc, "Zone.Quarter.Stairs", k, self.cfg["stairs"], intensity=35.0, radius=650.0,
                          temp=2200.0, shadows=True, label="StairLamp", yaw=yaw)
        self.stats["lamps"] += 1
        self.stats["shadowed"] += 1

    # ------------------------------------------------------------------
    # Wings and cabins
    # ------------------------------------------------------------------

    def wings(self):
        # A quarter of the cabins are open and lived in (fixed by the seed).
        all_slots = [(k, s, side, i) for k in (1, 2, 3) for s in (1, -1) for side in (1, -1) for i in range(6)]
        rng = random.Random(SEED + 1)
        for k in (1, 2, 3):
            for s in (1, -1):
                slots = [t for t in all_slots if t[0] == k and t[1] == s]
                self.open_cabins += rng.sample(slots, 3)
        for k in (1, 2, 3):
            for s in (1, -1):
                self.wing(k, s)

    def X(self, s, a, b=None):
        if b is None:
            return s * a
        return (min(s * a, s * b), max(s * a, s * b))

    def wing(self, k, s):
        P = self.P
        z = DZ[k - 1]
        name = "Deck%d/%s" % (k, "East" if s > 0 else "West")
        P.at(name + "/Shell")
        xa, xb = self.X(s, HUB, WING_END)
        pieces.floor(P, xa, xb, -CORR, CORR, z)
        pieces.floor(P, xa, xb, -CORR, CORR, z + CH, ceiling=True)
        for side in (1, -1):
            cuts = []
            for i in range(6):
                fa, fb = self.X(s, SLOT0 + i * SLOT + 50.0, SLOT0 + i * SLOT + 450.0)
                cuts.append({"s0": fa, "s1": fb, "kind": "frame"})
            wa, wb = self.X(s, HUB + 40.0, WING_END)
            pieces.wall(P, "x", side * CORR, wa, wb, z, CH, -side, cuts, "CorrWall")
        end_door = (k in (1, 3))
        pieces.wall(P, "y", s * WING_END, -CORR, CORR, z, CH, -s,
                    [{"s0": -CORR, "s1": CORR, "kind": "frame"}] if end_door else [], "EndWall")
        # Cabins.
        base = 0 if s > 0 else 12
        for side in (1, -1):
            for i in range(6):
                num = base + (0 if side > 0 else 6) + i + 1
                text = "%d%02d" % (k, num)
                cx = self.X(s, SLOT0 + i * SLOT + 250.0)
                is_open = (k, s, side, i) in self.open_cabins
                P.at(name + "/Cabins")
                pieces.door(P, "x", side * CORR, cx, z, -side, "cabin", zone(k), k, locked=not is_open,
                            power="FREEZE", label="Cabin%s" % text)
                self.stats["doors"] += 1
                pieces.number(P, text, "x", side * CORR, cx, z + 228.0, -side)
                if is_open:
                    self.cabin(k, s, side, i, text)
        # Corridor lights, emergency lights, dressing.
        P.at(name + "/Lights")
        for j, lx in enumerate((1150.0, 1850.0, 2550.0, 3250.0, 3900.0)):
            self.lamp((self.X(s, lx), 70.0 if j % 2 else -70.0, z + CH), k, intensity=135.0, radius=520.0,
                      temp=5200.0, outer=56.0, mesh_scale=0.8)
        for j, lx in enumerate((1500.0, 3000.0)):
            side = 1 if j % 2 == 0 else -1
            self.emergency((self.X(s, lx), side * (CORR - 6.0), z + 270.0), k, yaw=-90.0 * side)
        self.corridor_dressing(k, s, z)
        if k == 1:
            self.end_room(k, s, "Infirmary" if s > 0 else "Laundry")
        elif k == 3:
            if s < 0:
                self.lounge()
            else:
                P.at(name + "/Maintenance")
                pieces.door(P, "y", s * WING_END, 0.0, z, -s, "cabin", zone(k), k, locked=True, power="FREEZE",
                            label="MaintenanceDoor")
                self.stats["doors"] += 1
                pieces.point_lamp(P, (s * (WING_END - 8.0), 0.0, z + 285.0), zone(k), k, self.cfg["steady"], intensity=8.0,
                                  radius=300.0, color=(255, 40, 10), label="DoorStatus")
                self.stats["lamps"] += 1
        else:
            P.at(name + "/End")
            P.mesh("SM_Wall_Tech_A", (s * (WING_END - 2.0), s * 75.0, z), kit.yaw_for_normal(-s, 0.0), cull=4000.0)
            P.mesh("SM_Fire_Extinguisher", (s * (WING_END - 15.0), -150.0, z + 90.0), 90.0 if s > 0 else -90.0, cull=3000.0)

    def corridor_dressing(self, k, s, z):
        P = self.P.at("Deck%d/%s/Props" % (k, "East" if s > 0 else "West"))
        # Pipe runs in the upper corners of the corridor.
        for side in (1, -1):
            for j in range(10):
                x0 = HUB + 60.0 + j * 300.0
                if x0 + 300.0 > WING_END:
                    break
                xs = self.X(s, x0) if s > 0 else self.X(s, x0 + 300.0)
                P.mesh("SM_Pipe_Long_A", (xs, side * (CORR - 18.0), z + CH - 22.0), 0.0, collision=False, shadow=False, cull=4500.0)
        # A few objects left in the corridor.
        for _ in range(3):
            x = self.X(s, self.rng.uniform(HUB + 300.0, WING_END - 300.0))
            y = self.rng.choice((-1, 1)) * (CORR - 80.0)
            m = self.rng.choice(("SM_Crate_B", "SM_Crate_C", "SM_Crate_C_Open", "SM_Crate_A"))
            P.mesh(m, (x, y, z), self.rng.uniform(0, 360), cull=4000.0)
        self.dress.corridor(k, s, z, self.X, CORR, CH, HUB, SLOT0, SLOT, WING_END)

    def cabin(self, k, s, side, i, text):
        P = self.P.at("Deck%d/%s/Cabin%s" % (k, "East" if s > 0 else "West", text))
        z = DZ[k - 1]
        xa, xb = self.X(s, SLOT0 + i * SLOT + 20.0, SLOT0 + i * SLOT + 480.0)
        if side > 0:
            ya, yb = CORR + 41.0, CORR + 41.0 + CABIN_DEPTH
        else:
            ya, yb = -(CORR + 41.0 + CABIN_DEPTH), -(CORR + 41.0)
        fa, fb = self.X(s, SLOT0 + i * SLOT + 50.0, SLOT0 + i * SLOT + 450.0)
        front = "s" if side > 0 else "n"
        pieces.room_walls(P, xa, xb, ya, yb, z, CH, cuts={front: [{"s0": fa, "s1": fb, "kind": "gap", "top": CH}]},
                          label="CabinWall")
        fx0, fx1 = self.X(s, SLOT0 + i * SLOT, SLOT0 + i * SLOT + SLOT)
        pieces.floor(P, fx0, fx1, min(ya, yb) - 41.0 if side < 0 else CORR, max(ya, yb) + 41.0 if side > 0 else -CORR, z)
        pieces.floor(P, xa, xb, ya, yb, z + CH, ceiling=True)
        # Furniture: bunk (sofa) against the back wall, desk + chair, shelf, personal clutter.
        cx = (xa + xb) * 0.5
        back = yb - 45.0 if side > 0 else ya + 45.0
        back_yaw = 180.0 if side > 0 else 0.0
        rng = self.rng
        P.mesh("SM_Sofa_A", (cx + rng.uniform(-60, 60), back, z), back_yaw, label="Bunk")
        P.mesh("SM_Cushion_A", (cx - 60.0, back, z + 50.0), rng.uniform(0, 360), collision=False, cull=1500.0)
        dx = xa + 60.0 if rng.random() < 0.5 else xb - 60.0
        dy = (ya + yb) * 0.5
        P.mesh("SM_Table_B", (dx, dy, z + 72.0), 90.0, (0.7, 0.8, 1.0), label="Desk")
        P.mesh("SM_Table_B_Leg", (dx, dy, z), 90.0, cull=2500.0)
        P.mesh("SM_Chair_B", (dx + (60.0 if dx < cx else -60.0), dy + rng.uniform(-30, 30), z), rng.uniform(0, 360), cull=2500.0)
        self.dress.cabin(xa, xb, ya, yb, z, side, dx, dy, cx)
        for _ in range(rng.randint(1, 3)):
            m = rng.choice(("SM_Cup_A", "SM_Paper_Stack_A", "SM_Keyboard_A"))
            P.mesh(m, (dx + rng.uniform(-15, 15), dy + rng.uniform(-50, 50), z + 77.0), rng.uniform(0, 360), collision=False, cull=1500.0)
        sx = xb - 50.0 if dx < cx else xa + 50.0
        P.mesh("SM_Shelf_A", (sx - 40.0, yb - 2.0 if side > 0 else ya + 2.0, z), back_yaw, cull=3000.0)
        if rng.random() < 0.6:
            P.mesh("SM_Crate_C_Open", (sx, (ya + yb) * 0.5 + side * 60.0, z), rng.uniform(0, 360), cull=2500.0)
        if rng.random() < 0.5:
            P.mesh("SM_Flower_Vase_A", (sx, back, z + 0.0), 0.0, collision=False, cull=2500.0)
        self.lamp((cx, (ya + yb) * 0.5, z + CH - 8.0), k, kind="point", flicker=rng.random() < 0.2,
                  intensity=16.0, radius=480.0, temp=2600.0, mesh="SM_Light_E", label="CabinLamp")
        self.stats["open_cabins"] += 1

    # ------------------------------------------------------------------
    # Rooms at the corridor ends
    # ------------------------------------------------------------------

    def end_room(self, k, s, kind):
        P = self.P.at("Deck%d/%s/%s" % (k, "East" if s > 0 else "West", kind))
        z = DZ[k - 1]
        xa, xb = self.X(s, WING_END + 41.0, WING_END + 1241.0)
        ya, yb = -500.0, 500.0
        near = "w" if s > 0 else "e"
        pieces.room_walls(P, xa, xb, ya, yb, z, CH, cuts={near: [{"s0": -CORR, "s1": CORR, "kind": "gap", "top": CH}]},
                          label="RoomWall")
        fx0, fx1 = self.X(s, WING_END, WING_END + 1241.0)
        pieces.floor(P, fx0, fx1, ya, yb, z)
        pieces.floor(P, xa, xb, ya, yb, z + CH, ceiling=True)
        pieces.door(P, "y", s * WING_END, 0.0, z, -s, "cabin", zone(k), k, power="FREEZE", label=kind + "Door")
        self.stats["doors"] += 1
        far = self.X(s, WING_END + 1200.0)
        if kind == "Infirmary":
            for j, y in enumerate((-300.0, 0.0, 300.0)):
                P.mesh("SM_Recliner_A", (far - 120.0, y, z), -90.0, label="MedBed")
                P.mesh("SM_Monitor_Pole_A", (far - 60.0, y + 90.0, z + 135.0), 0.0, collision=False, cull=3000.0)
                self.dress.lit("SM_Monitor_A", "SM_Monitor_A_Screen", (far - 60.0, y + 90.0, z + 135.0), 90.0 if s > 0 else -90.0,
                               mat=("MI_Q_Screen_Green", "MI_Q_Screen_Text", "MI_Q_Screen_Orange")[j], collision=False, cull=3000.0)
            self.dress.lit("SM_Console_A", "SM_Console_A_Screens", (self.X(s, WING_END + 300.0), yb - 2.0, z), 180.0, mat="MI_Q_Screen_Radar")
            self.dress.lit("SM_Console_B", "SM_Console_B_Screen", (self.X(s, WING_END + 600.0), yb - 2.0, z), 180.0, mat="MI_Q_Screen_Feed")
            pieces.sign(P, "MI_Decal_Sign_First_Aid", "x", -CORR, self.X(s, WING_END - 500.0), z + 258.0, +1, size=36.0)
            P.mesh("SM_Shelf_B", (self.X(s, WING_END + 400.0), ya + 2.0, z), 0.0)
            P.mesh("SM_Crate_C", (self.X(s, WING_END + 500.0), ya + 40.0, z), 20.0, cull=2500.0)
            for x in (WING_END + 300.0, WING_END + 650.0, WING_END + 1000.0):
                self.lamp((self.X(s, x), 0.0, z + CH), k, intensity=130.0, radius=650.0, temp=7000.0, outer=55.0, mesh_scale=0.8,
                          flicker=(x > WING_END + 800.0))
        else:
            for j in range(4):
                P.mesh("SM_Wall_Pipes_B" if j % 2 else "SM_Wall_Pipes_A", (self.X(s, WING_END + 200.0 + j * 200.0) if s > 0 else
                       self.X(s, WING_END + 200.0 + (j + 1) * 200.0), yb, z), 180.0, cull=6000.0)
            self.dress.lit("SM_Console_E", "SM_Console_E_Screen", (far - 80.0 * s, 0.0, z), -90.0 * s, mat="MI_Q_Screen_Orange")
            for j in range(5):
                P.mesh(self.rng.choice(("SM_Crate_A", "SM_Crate_B", "SM_Crate_C")),
                       (self.X(s, WING_END + 200.0 + j * 180.0), ya + 50.0 + self.rng.uniform(0, 60), z), self.rng.uniform(0, 360), cull=4000.0)
            P.mesh("SM_Shelf_B", (far - 200.0 * s, ya + 2.0, z), 0.0)
            self.lamp((self.X(s, WING_END + 750.0), 0.0, z + CH), k, intensity=95.0, radius=700.0, temp=3300.0, outer=65.0,
                      mesh_scale=0.8, flicker=True)
            self.lamp((self.X(s, WING_END + 300.0), -150.0, z + CH), k, intensity=90.0, radius=650.0, temp=3000.0, outer=60.0,
                      mesh_scale=0.8, flicker=False)
        self.emergency((far, 0.0, z + 260.0), k, yaw=0.0 if s < 0 else 180.0)

    def lounge(self):
        k, s = 3, -1
        z = DZ[2]
        P = self.P.at("Deck3/West/Lounge")
        xa, xb = -(WING_END + 1641.0), -(WING_END + 41.0)
        ya, yb = -800.0, 800.0
        h = TOP - z
        glass = {"glass": LOUNGE_GLASS, "glass_label": "LoungeGlass"}
        pieces.room_walls(P, xa, xb, ya, yb, z, h, cuts={
            "e": [{"s0": -CORR, "s1": CORR, "kind": "gap", "top": CH}],
            "w": [dict(glass, s0=-720.0, s1=720.0, kind="window", sill=60.0, top=400.0)],
            "n": [dict(glass, s0=xa + 200.0, s1=xa + 800.0, kind="window", sill=60.0, top=400.0)],
            "s": [dict(glass, s0=xa + 200.0, s1=xa + 800.0, kind="window", sill=60.0, top=400.0)],
        }, label="LoungeWall")
        pieces.floor(P, xa, -WING_END, ya, yb, z)
        pieces.floor(P, xa, xb, ya, yb, TOP, ceiling=True)
        pieces.door(P, "y", -WING_END, 0.0, z, +1, "cabin", zone(k), k, power="FORCE_OPEN", label="LoungeDoor")
        self.stats["doors"] += 1
        # Seats turned to the window, with what was left on them.
        for y in (-420.0, 0.0, 420.0):
            P.mesh("SM_Sofa_A", (xa + 330.0, y, z), 90.0, label="Sofa")
            P.mesh("SM_Table_B", (xa + 200.0, y, z + 40.0), 90.0, (0.5, 0.5, 1.0))
            P.mesh("SM_Table_B_Leg", (xa + 200.0, y, z), 90.0)
            P.mesh("SM_Cushion_A", (xa + 330.0, y + self.rng.uniform(-80, 80), z + 52.0), self.rng.uniform(0, 360),
                   collision=False, cull=2500.0)
        P.mesh("SM_Cup_A", (xa + 195.0, 20.0, z + 45.0), 0.0, collision=False, cull=2000.0)
        P.mesh("SM_Cup_A", (xa + 210.0, -440.0, z + 45.0), 0.0, collision=False, cull=2000.0)
        P.mesh("SM_Paper_Stack_A", (xa + 200.0, 400.0, z + 45.0), 30.0, collision=False, cull=2000.0)
        for (x, y) in ((xb - 150.0, 650.0), (xb - 150.0, -650.0)):
            P.mesh("SM_Planter_C", (x, y, z), 0.0)
            P.mesh("SM_Tree_D", (x, y, z + 95.0), self.rng.uniform(0, 360), collision=False)
        # Low planter in the middle, so nothing stands between the room and the window.
        P.mesh("SM_Planter_A", (xa + 950.0, 0.0, z), 0.0)
        for (dx, dy) in ((-40.0, -30.0), (35.0, 40.0), (0.0, 0.0)):
            P.mesh("SM_Tropical_Plant_B", (xa + 950.0 + dx, dy, z + 38.0), self.rng.uniform(0, 360), collision=False)
        P.mesh("SM_Recliner_A", (xa + 700.0, 500.0, z), 120.0)
        P.mesh("SM_Recliner_A", (xa + 700.0, -500.0, z), 60.0)
        # Wall modules on the back wall either side of the door.
        for a in (-760.0, 300.0):
            pieces.attach(P, "SM_Wall_Attachment_Large_B" if a < 0 else "SM_Wall_Attachment_Large_A", "y", xb, a, 300.0, z, -1)
        # Dim warm lamps, the window does the rest.
        for (x, y) in ((xa + 500.0, -450.0), (xa + 500.0, 450.0), (xb - 400.0, 0.0)):
            self.lamp((x, y, TOP), k, intensity=110.0, radius=700.0, temp=2700.0, outer=50.0, mesh_scale=0.8)
        # Cold rim light from the window side on the sofas (no fixture: it reads as the planet's glow).
        for y in (-420.0, 420.0):
            a = pieces.spot_lamp(P, (xa + 60.0, y, z + 330.0), zone(k), k, self.cfg["steady"], intensity=60.0, radius=800.0,
                                 temp=10000.0, outer=40.0, shadows=False, mesh=None, label="RimLight")
            a.get_editor_property("spot").set_editor_property("relative_rotation", unreal.Rotator(roll=0.0, pitch=-28.0, yaw=0.0))
            self.stats["lamps"] += 1
        self.emergency((xb - 10.0, 500.0, z + 300.0), k, yaw=180.0)
        # Outside: star field, a gas giant filling the bottom of the window, its moon, their sun.
        P.at("Exterior")
        planet_mi, moon_mi, stars_mi = dressing.ensure_space()
        P.mesh("/Engine/BasicShapes/Sphere", (-4841.0, 0.0, 1100.0), 0.0, (SKY_SCALE,) * 3, label="StarField",
               collision=False, shadow=False, material=stars_mi)
        P.mesh("SM_Planet", PLANET_C, 0.0, (PLANET_R / 50.0,) * 3, collision=False, material=planet_mi)
        P.mesh("SM_Moon", (-38000.0, 14000.0, 4500.0), 0.0, (35.0, 35.0, 35.0), collision=False, material=moon_mi)
        # A distant "sun" north-east of the planet: lights its upper limb and the moon, never reaches the ship.
        pieces.point_lamp(P, STAR_LAMP, zone(3), 3, self.cfg["sky"], intensity=STAR_INTENSITY, radius=STAR_RADIUS,
                          shadows=False, mesh=None, color=(255, 238, 218), label="Starlight")

    def south_exit(self):
        P = self.P.at("Deck1/SouthExit")
        z = 0.0
        xa, xb = EXIT_X - 250.0, EXIT_X + 250.0
        ya, yb = -1500.0, -HUB - 41.0
        pieces.room_walls(P, xa, xb, ya, yb, z, DECK_H, cuts={
            "n": [{"s0": EXIT_X - 195.0, "s1": EXIT_X + 195.0, "kind": "gap", "top": 405.0}],
            "s": [{"s0": EXIT_X - 200.0, "s1": EXIT_X + 200.0, "kind": "frame"}],
        }, label="AirlockWall")
        pieces.floor(P, xa, xb, ya, -HUB, z)
        pieces.floor(P, xa, xb, ya, yb, DECK_H, ceiling=True)
        pieces.door(P, "x", ya, EXIT_X, z, +1, "cabin", zone(1), 1, locked=True, power="FREEZE", label="EngineeringDoor")
        self.stats["doors"] += 1
        pieces.number(P, "001", "x", ya, EXIT_X, z + 250.0, +1, size=2.0, label="Sign")
        self.lamp((EXIT_X, -1150.0, DECK_H), 1, flicker=True, intensity=90.0, radius=650.0, temp=3600.0, outer=50.0, mesh_scale=0.8)
        self.emergency((xa + 10.0, -1150.0, 300.0), 1, yaw=0.0)
        self.lamp((EXIT_X + 120.0, ya + 150.0, DECK_H), 1, flicker=False, intensity=70.0, radius=550.0, temp=3000.0, outer=55.0,
                  mesh_scale=0.8)
        P.mesh("SM_Crate_A", (xb - 60.0, ya + 70.0, z), 10.0, cull=4000.0)
        P.mesh("SM_Crate_B", (xb - 60.0, ya + 150.0, z), -15.0, cull=4000.0)

    # ------------------------------------------------------------------
    # Atmosphere, player start, world settings
    # ------------------------------------------------------------------

    def atmosphere(self, world):
        P = self.P.at("Atmosphere")
        ppv = P.spawn(unreal.PostProcessVolume, (0.0, 0.0, 600.0), 0.0, "PostProcess")
        ppv.set_editor_property("unbound", True)
        st = ppv.get_editor_property("settings")
        for k, v in (("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL),
                     ("auto_exposure_apply_physical_camera_exposure", False),
                     ("auto_exposure_bias", EXPOSURE_BIAS),
                     ("indirect_lighting_intensity", INDIRECT),
                     ("bloom_intensity", 0.45),
                     ("vignette_intensity", 0.55),
                     ("film_grain_intensity", 0.18),
                     ("color_saturation", unreal.Vector4(0.82, 0.86, 0.92, 1.0)),
                     ("color_contrast", unreal.Vector4(1.08, 1.08, 1.08, 1.0)),
                     ("color_gain_shadows", unreal.Vector4(0.86, 0.93, 1.05, 1.0)),
                     ("local_exposure_highlight_contrast_scale", 0.75),
                     ("local_exposure_shadow_contrast_scale", 0.85)):
            try:
                st.set_editor_property("override_" + k, True)
                st.set_editor_property(k, v)
            except Exception as e:
                kit.log("PPV setting %s: %s" % (k, e))
        ppv.set_editor_property("settings", st)
        fog = P.spawn(unreal.ExponentialHeightFog, (0.0, 0.0, -200.0), 0.0, "Fog")
        fc = fog.get_editor_property("component")
        for k, v in (("fog_density", 0.02), ("fog_height_falloff", 0.04),
                     ("fog_inscattering_luminance", unreal.LinearColor(0.004, 0.006, 0.009, 1.0)),
                     ("enable_volumetric_fog", True), ("volumetric_fog_extinction_scale", 1.2),
                     ("volumetric_fog_distance", 4000.0),
                     ("volumetric_fog_albedo", unreal.Color(r=200, g=205, b=215, a=255))):
            try:
                fc.set_editor_property(k, v)
            except Exception as e:
                kit.log("Fog setting %s: %s" % (k, e))
        P.at("Gameplay")
        P.spawn(unreal.PlayerStart, (0.0, -560.0, 100.0), 90.0, "PlayerStart")
        gm = unreal.EditorAssetLibrary.load_blueprint_class(GAME_MODE)
        ws = world.get_world_settings()
        if gm:
            ws.set_editor_property("default_game_mode", gm)

    # ------------------------------------------------------------------

    def build(self, world):
        removed = self.P.clear()
        kit.log("Removed %d actors from the previous build" % removed)
        self.hub()
        self.elevators()
        self.stairs()
        self.wings()
        self.south_exit()
        self.atmosphere(world)
        self.stats.update(self.dress.stats)
        self.stats["instances"] = self.P.instances
        self.stats["instance_groups"] = self.P.flush()
        self.stats["actors"] = self.P.total()
        return self.stats


def open_level():
    eal = unreal.EditorAssetLibrary
    if eal.does_asset_exist(LEVEL):
        unreal.EditorLoadingAndSavingUtils.load_map(LEVEL)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    else:
        world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        unreal.EditorLoadingAndSavingUtils.save_map(world, LEVEL)
    return world


def run(save=True):
    world = open_level()
    stats = Quarters().build(world)
    kit.log("Built: %s" % stats)
    if save:
        unreal.EditorLoadingAndSavingUtils.save_map(world, LEVEL)
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
        kit.log("Saved %s" % LEVEL)
    return stats
