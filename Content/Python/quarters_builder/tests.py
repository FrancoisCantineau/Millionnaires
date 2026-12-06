"""In-editor checks and captures for L_Quarters (needs the full editor, not the commandlet).

Run:  UnrealEditor.exe Millionnaires.uproject -ExecCmds="py qb_test.py"   (or `py qb_test.py` in the console)

1. Simulate: captures of the zone in its normal state, then during `ship.powercut Zone.Quarter`.
2. Play In Editor with the player:
   - a cabin door opens when the player comes and closes after they leave;
   - the elevator comes, opens, takes the player up and down;
   - the service stairs can be climbed from deck 1 to deck 2;
   - `ship.powercut Zone.Quarter.Deck2` darkens deck 2 only and lights its emergency lamps;
   - `ship.powercut Zone.Quarter` stops the elevator; `ship.powerrestore` brings everything back;
   - average frame time in a few places.
Results: Saved/QuartersTests/results.json and *.png. The editor quits at the end.
"""
import json
import math
import os

import unreal

LEVEL = "/Game/Millionnaires/Maps/Quarters/L_Quarters"
OUT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "QuartersTests")
RES = (1920, 1080)

V = unreal.Vector
R = lambda pitch, yaw: unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw)

VIEWS = [
    ("01_shaft_from_deck1", V(0, -650, 170), R(28, 90)),
    ("02_shaft_from_deck3_walkway", V(-650, -650, 1070), R(-28, 45)),
    ("03_common_room", V(700, -700, 230), R(-12, 140)),
    ("04_refectory", V(-100, 150, 200), R(-10, 200)),
    ("05_elevators", V(300, 250, 170), R(0, 90)),
    ("06_cabin_corridor_deck2", V(900, 0, 620), R(-3, 0)),
    ("07_cabin_corridor_deck1_west", V(-900, 0, 170), R(-3, 180)),
    ("08_inhabited_cabin", V(2930, 660, 200), R(-15, -130)),
    ("09_stairs", V(-660, -900, 170), R(10, -90)),
    ("10_stairs_half_landing", V(-340, -1700, 400), R(20, 90)),
    ("11_observation_lounge", V(-4200, 0, 1080), R(-5, 180)),
    ("12_lounge_window", V(-4900, 350, 1060), R(2, 195)),
    ("13_south_exit", V(250, -350, 200), R(0, -90)),
    ("14_airlock", V(250, -900, 170), R(0, -90)),
    ("15_infirmary", V(4150, -420, 210), R(-10, 25)),
    ("16_lounge_from_door", V(-4250, -550, 1180), R(-6, 172)),
    ("17_lounge_planet_from_sofa", V(-5250, 150, 1050), R(4, 186)),
]
CUT_VIEWS = [
    ("20_powercut_shaft", V(0, -650, 170), R(28, 90)),
    ("21_powercut_common_room", V(700, -700, 230), R(-12, 140)),
    ("22_powercut_corridor", V(900, 0, 620), R(-3, 0)),
    ("23_powercut_stairs", V(-660, -900, 170), R(10, -90)),
    ("24_powercut_elevators", V(300, 250, 170), R(0, 90)),
]

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def log(msg):
    unreal.log_warning("[qbtest] " + str(msg))


def game_world():
    return ues.get_game_world()


def now(world):
    return unreal.GameplayStatics.get_time_seconds(world)


def actors_of(world, cls):
    return list(unreal.GameplayStatics.get_all_actors_of_class(world, cls))


def label(a):
    try:
        return a.get_actor_label()
    except Exception:
        return a.get_name()


def find(world, cls, text):
    for a in actors_of(world, cls):
        if text in label(a):
            return a
    return None


def zone_of(a):
    return a.get_editor_property("zone_type").export_text()


def lamp_state(a):
    c = a.get_editor_property("light_component")
    if c is None:
        return None
    col = c.get_editor_property("light_color")
    return {"visible": bool(c.is_visible()), "intensity": float(c.get_editor_property("intensity")),
            "red": col.r > 200 and col.g < 60 and col.b < 60}


def lamps_summary(world):
    out = {}
    for cls in (unreal.ShipSpotLamp, unreal.ShipPointLamp):
        for a in actors_of(world, cls):
            st = lamp_state(a)
            if st is None:
                continue
            z = zone_of(a).replace('(TagName="', "").replace('")', "") or "none"
            emerg = "Emergency" in label(a) or "Stair" in label(a)
            key = "%s/%s" % (z, "emergency" if emerg else "normal")
            d = out.setdefault(key, {"n": 0, "lit": 0, "red": 0})
            d["n"] += 1
            d["lit"] += int(st["visible"] and st["intensity"] > 0.01)
            d["red"] += int(st["visible"] and st["red"] and st["intensity"] > 0.01)
    return out


class Runner(object):
    def __init__(self):
        os.makedirs(OUT, exist_ok=True)
        self.results = {}
        self.gen = self.script()
        self.wait_frames = 0
        self.wait_until = None
        self.dts = None
        self.busy = False
        self.done = False
        self.handle = unreal.register_slate_post_tick_callback(self.tick)

    def tick(self, dt):
        # Starting Simulate / PIE ticks Slate from inside the script: ignore those nested ticks.
        if self.busy or self.done:
            return
        self.busy = True
        try:
            self._tick(dt)
        finally:
            self.busy = False

    def _tick(self, dt):
        if self.dts is not None:
            self.dts.append(dt)
        if self.wait_frames > 0:
            self.wait_frames -= 1
            return
        if self.wait_until is not None:
            w = game_world()
            if w is None or now(w) < self.wait_until:
                return
            self.wait_until = None
        try:
            cmd = next(self.gen)
        except StopIteration:
            self.finish()
            return
        except Exception as e:
            import traceback
            log("ERROR " + traceback.format_exc())
            self.results["error"] = str(e)
            self.finish()
            return
        if cmd is None:
            return
        kind, value = cmd
        if kind == "frames":
            self.wait_frames = int(value)
        elif kind == "seconds":
            self.wait_until = now(game_world()) + float(value)

    def finish(self):
        self.done = True
        unreal.unregister_slate_post_tick_callback(self.handle)
        with open(os.path.join(OUT, "results.json"), "w", encoding="utf-8") as f:
            json.dump(self.results, f, indent=2, ensure_ascii=False)
        log("RESULTS " + json.dumps(self.results, ensure_ascii=False))
        try:
            if game_world() is not None:
                les.editor_request_end_play()
        except Exception:
            pass
        if os.environ.get("QB_TEST_QUIT", "1") == "1":
            unreal.SystemLibrary.quit_editor()

    # ------------------------------------------------------------------

    def shoot(self, name, loc, rot):
        ues.set_level_viewport_camera_info(loc, rot)
        yield ("frames", 75)
        unreal.AutomationLibrary.take_high_res_screenshot(RES[0], RES[1], os.path.join(OUT, name + ".png"))
        yield ("frames", 20)

    def script(self):
        les.load_level(LEVEL)
        yield ("frames", 200)
        world = ues.get_editor_world()
        all_actors = eas.get_all_level_actors()
        self.results["editor_actors"] = len(all_actors)
        self.results["builder_actors"] = len([a for a in all_actors if unreal.Name("QuartersBuilder") in a.tags])
        self.results["static_mesh_actors"] = len([a for a in all_actors if isinstance(a, unreal.StaticMeshActor)])

        # --- 1. Simulate captures ---------------------------------------
        if os.environ.get("QB_TEST_CAPTURES", "1") == "1":
            for c in self.captures():
                yield c
        # --- 2. Play In Editor -----------------------------------------
        if os.environ.get("QB_TEST_PIE", "1") == "1":
            for c in self.pie():
                yield c

    def captures(self):
        les.editor_play_simulate()
        yield ("frames", 240)
        only = [p for p in os.environ.get("QB_TEST_VIEWS", "").split(",") if p]
        keep = lambda n: not only or any(n.startswith(p) for p in only)
        for (n, l, r) in VIEWS:
            if keep(n):
                for c in self.shoot(n, l, r):
                    yield c
        sim = game_world()
        unreal.SystemLibrary.execute_console_command(sim, "ship.powercut Zone.Quarter")
        yield ("seconds", 3.0)
        self.results["simulate_powercut_all_lamps"] = lamps_summary(sim)
        for (n, l, r) in CUT_VIEWS:
            if keep(n):
                for c in self.shoot(n, l, r):
                    yield c
        unreal.SystemLibrary.execute_console_command(sim, "ship.powerrestore")
        yield ("frames", 30)
        les.editor_request_end_play()
        yield ("frames", 120)

    def pie(self):
        les.editor_request_begin_play()
        yield ("frames", 240)
        w = game_world()
        pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
        self.results["pie_pawn"] = pawn.get_class().get_name() if pawn else None
        if pawn is None:
            self.results["error"] = "no player pawn in PIE"
            return

        def go(x, y, z, yaw=0.0):
            pawn.set_actor_location_and_rotation(V(x, y, z), R(0, yaw), False, True)
            ctrl = pawn.get_controller()
            if ctrl:
                ctrl.set_control_rotation(R(0, yaw))

        # Frame time in a few places.
        fps = {}
        for name, (x, y, z, yaw) in (("hub_deck1", (0, -600, 120, 90)), ("corridor_deck2", (900, 0, 570, 0)),
                                     ("walkway_deck3", (-650, -650, 1020, 45))):
            go(x, y, z, yaw)
            yield ("seconds", 1.5)
            self.dts = []
            yield ("seconds", 3.0)
            d = sorted(self.dts)
            self.dts = None
            if d:
                avg = sum(d) / len(d)
                fps[name] = {"avg_ms": round(avg * 1000, 1), "fps": round(1.0 / avg, 1), "p95_ms": round(d[int(len(d) * 0.95) - 1] * 1000, 1)}
        self.results["frame_time"] = fps

        # Door: open cabin 104 (deck 1 east, north side, slot 3).
        door = find(w, unreal.ShipDoor, "Cabin104")
        res = {"found": door is not None}
        if door:
            p = door.get_actor_location()
            go(p.x, p.y - 400.0, p.z + 100.0, 90.0)
            yield ("seconds", 1.0)
            res["closed_far"] = not door.is_open()
            go(p.x, p.y - 120.0, p.z + 100.0, 90.0)
            yield ("seconds", 2.0)
            res["open_near"] = door.is_open()
            leaf = door.get_editor_property("leaf")
            res["leaf_offset"] = round(leaf.get_editor_property("relative_location").y + 200.0, 1)
            go(p.x, p.y - 900.0, p.z + 100.0, 90.0)
            yield ("seconds", 4.0)
            res["closed_after"] = not door.is_open()
        locked = find(w, unreal.ShipDoor, "Cabin101")
        if locked:
            p = locked.get_actor_location()
            go(p.x, p.y - 120.0, p.z + 100.0, 90.0)
            yield ("seconds", 2.0)
            res["locked_101_stays_closed"] = not locked.is_open()
        self.results["door"] = res

        # Elevator E1 (x = -300): call it on deck 1, ride to deck 2, ride back.
        elev = find(w, unreal.ShipElevator, "Elevator")
        res = {"found": elev is not None}
        if elev:
            el = elev.get_actor_location()
            land = elev.get_editor_property("stops")[0].landing_door
            go(el.x, 660.0, 110.0, 90.0)          # in front of the deck 1 landing door
            yield ("seconds", 4.0)
            res["landing_door_opens"] = bool(land and land.is_open())
            go(el.x, el.y + 200.0, 110.0, 270.0)  # inside the cabin
            yield ("seconds", 0.5)
            cur = unreal.GameplayStatics.get_player_pawn(w, 0)
            res["in_cabin"] = {"pos": [round(v, 0) for v in (pawn.get_actor_location().x, pawn.get_actor_location().y, pawn.get_actor_location().z)],
                               "same_pawn": cur == pawn,
                               "mode": str(pawn.get_editor_property("character_movement").movement_mode) if hasattr(pawn, "character_movement") else None}
            start_stop = elev.get_current_stop()
            t0 = now(w)
            moved = False
            for _ in range(80):
                yield ("seconds", 0.25)
                if elev.is_moving():
                    moved = True
                if moved and not elev.is_moving():
                    break
            res["ride_up"] = {"from_stop": start_stop, "to_stop": elev.get_current_stop(),
                              "seconds": round(now(w) - t0, 1), "player_z": round(pawn.get_actor_location().z, 0)}
            # Ride on: shuttle mode goes on to the next stop; wait for one more trip.
            t0 = now(w)
            moved = False
            for _ in range(80):
                yield ("seconds", 0.25)
                if elev.is_moving():
                    moved = True
                if moved and not elev.is_moving():
                    break
            res["ride_next"] = {"to_stop": elev.get_current_stop(), "seconds": round(now(w) - t0, 1),
                                "player_z": round(pawn.get_actor_location().z, 0)}
            # Power cut while moving.
            t0 = now(w)
            for _ in range(60):
                yield ("seconds", 0.25)
                if elev.is_moving():
                    break
            res["moving_before_cut"] = elev.is_moving()
            unreal.SystemLibrary.execute_console_command(w, "ship.powercut Zone.Quarter")
            yield ("seconds", 3.0)
            cab = elev.get_editor_property("cabin").get_editor_property("relative_location").z
            stop = elev.get_current_stop()
            stops = elev.get_editor_property("stops")
            res["during_cut"] = {"moving": elev.is_moving(), "powered": elev.is_powered(), "stop": stop,
                                 "cabin_z": round(cab, 0),
                                 "landing_doors_open": [bool(s.landing_door and s.landing_door.is_open()) for s in stops]}
            self.results["lamps_during_powercut_all"] = lamps_summary(w)
            yield ("seconds", 2.0)
            res["during_cut_later"] = {"moving": elev.is_moving(), "cabin_z": round(elev.get_editor_property("cabin").get_editor_property("relative_location").z, 0)}
            unreal.SystemLibrary.execute_console_command(w, "ship.powerrestore")
            yield ("seconds", 2.0)
            res["after_restore"] = {"powered": elev.is_powered()}
            self.results["lamps_after_restore_all"] = lamps_summary(w)
        self.results["elevator"] = res

        # Stairs: walk from deck 1 up to deck 2.
        res = {}
        go(-660.0, -930.0, 110.0, -90.0)
        cm = pawn.get_editor_property("character_movement") if hasattr(pawn, "character_movement") else None
        if cm:
            res["walk_speed"] = cm.get_editor_property("max_walk_speed")
        yield ("seconds", 1.0)
        cur = unreal.GameplayStatics.get_player_pawn(w, 0)
        res["same_pawn"] = cur == pawn
        res["attached"] = [x.get_name() for x in pawn.get_attached_actors()]
        try:
            hits = unreal.SystemLibrary.capsule_overlap_actors(w, V(-660.0, -930.0, 110.0), 80.0, 100.0, [], None, [pawn])
            res["overlaps_at_start"] = [(x.get_actor_label() if hasattr(x, "get_actor_label") else x.get_name()) for x in (hits or [])]
        except Exception as e:
            res["overlaps_at_start"] = str(e)
        res["pawn_comps_blocking"] = [c.get_name() for c in pawn.get_components_by_class(unreal.PrimitiveComponent)
                                      if c.get_collision_enabled() != unreal.CollisionEnabled.NO_COLLISION]
        res["at_start"] = [round(v, 0) for v in (pawn.get_actor_location().x, pawn.get_actor_location().y, pawn.get_actor_location().z)]
        if cm:
            res["mode"] = str(cm.movement_mode)
        z0 = pawn.get_actor_location().z
        legs = [((0.0, -1.0, 0.0), lambda p: p.y < -1680.0), ((1.0, 0.0, 0.0), lambda p: p.x > -360.0),
                ((0.0, 1.0, 0.0), lambda p: p.y > -930.0)]
        reached = []
        for (dx, dy, dz), done in legs:
            t_end = now(w) + 60.0
            while now(w) < t_end and not done(pawn.get_actor_location()):
                pawn.add_movement_input(V(dx, dy, dz), 1.0, True)
                yield ("frames", 1)
            p = pawn.get_actor_location()
            reached.append([round(p.x, 0), round(p.y, 0), round(p.z, 0), round(60.0 - (t_end - now(w)), 1)])
        res["start_z"] = round(z0, 0)
        res["path"] = reached
        res["climbed_to_deck2"] = pawn.get_actor_location().z > 450.0 + 60.0
        self.results["stairs"] = res

        # Power cut on deck 2 only.
        unreal.SystemLibrary.execute_console_command(w, "ship.powercut Zone.Quarter.Deck2")
        yield ("seconds", 0.3)
        self.results["lamps_deck2_cut_0.3s"] = {k: v for k, v in lamps_summary(w).items() if "Deck2" in k}
        yield ("seconds", 3.0)
        self.results["lamps_deck2_cut"] = lamps_summary(w)
        unreal.SystemLibrary.execute_console_command(w, "ship.powerrestore")
        yield ("seconds", 2.0)
        self.results["lamps_after_restore_deck2"] = {k: v for k, v in lamps_summary(w).items() if "Deck2" in k}
        les.editor_request_end_play()
        yield ("frames", 60)


_runner = None


def start():
    global _runner
    _runner = Runner()
