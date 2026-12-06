"""Stage 0 checks in the full editor (Play In Editor). Launch: UnrealEditor.exe <uproject> -ExecCmds="py s0_test.py"

1. The player starts in cabin c_o3.
2. Walk from c_o3 to the platform along the layout's path (rooms, connectors, the stairwell flights) with
   movement input only, no jump; a leg that gets stuck is logged and the pawn is put at its end.
3. The train: held at the Quarters platform while the power is cut, then Interact on the power panel;
   it must leave, stop at the Technique platform, and come back.
4. Captures (1920x1080) along the way.
S0_TEST_PHASES=walk,train selects the parts (both by default).
Results: Saved/Stage0Tests/results.json and *.png. The editor quits at the end (S0_TEST_QUIT=0 to keep it).
"""
import json
import math
import os

import unreal

from . import build, layout

LEVEL = build.MAP
OUT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Stage0Tests")
RES = (1920, 1080)
V = unreal.Vector
R = lambda pitch, yaw: unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw)
W = build.W

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def log(msg):
    unreal.log_warning("[s0test] " + str(msg))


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


def r0(v):
    return [round(v.x), round(v.y), round(v.z)]


# ---------------------------------------------------------------------------
# Walking route from the layout
# ---------------------------------------------------------------------------

def route(L, start, goal):
    """Local (x, y) waypoints from the centre of start to the centre of goal, with the deck z of each."""
    Rm = dict(L.by_id)
    for r in L.extras:
        Rm[r.id] = r
    rooms = L.path(start, goal)
    pts = []

    def add(x, y, z, note=""):
        pts.append((x, y, z, note))

    c = Rm[start].center()
    add(c[0], c[1], Rm[start].z0, start)
    for i in range(1, len(rooms)):
        r = Rm[rooms[i]]
        prev = pts[-1]
        if r.id == "esc":
            # stairwell: down (or up) the flights between the two decks
            z_in, z_out = Rm[rooms[i - 1]].z0, Rm[rooms[i + 1]].z0
            fl = [s for s in L.stairs if s["room"] == "esc" and min(z_in, z_out) - 1 <= s["z0"] and s["z1"] <= max(z_in, z_out) + 1]
            fl.sort(key=lambda s: -s["z1"] if z_out < z_in else s["z0"])
            for s in fl:
                top, bot = (s["y1"], s["z1"]), (s["y0"], s["z0"])
                a, b = (top, bot) if z_out < z_in else (bot, top)
                add(s["x"], a[0] + (110.0 if a[0] > 1900 else -110.0), a[1], "landing")
                add(s["x"], a[0], a[1], "flight")
                add(s["x"], b[0], b[1], "flight")
                add(s["x"], b[0] + (110.0 if b[0] > 1900 else -110.0), b[1], "landing")
            continue
        rp = getattr(r, "route_pts", None)
        if rp:
            # connector leg: along its centre line, entering at the end nearest to where we are
            q0, q1 = rp
            if math.hypot(q1[0] - prev[0], q1[1] - prev[1]) < math.hypot(q0[0] - prev[0], q0[1] - prev[1]):
                q0, q1 = q1, q0
            add(q0[0], q0[1], r.z0, r.id)
            add(q1[0], q1[1], r.z0, r.id)
            continue
        if r.shape in ("ring", "arc") and i + 1 < len(rooms):
            # around the ring / along the arc at mid band, from the entry towards the next room
            nr = Rm[rooms[i + 1]]
            nrp = getattr(nr, "route_pts", None)
            nxt = min(nrp, key=lambda q: math.hypot(q[0] - prev[0], q[1] - prev[1])) if nrp else nr.center()
            t = layout._f(r.d.get("t", 3))
            cx, cy = r.x + r.w * 0.5, r.y + r.h * 0.5
            rx, ry = r.w * 0.5 - t * 0.5, r.h * 0.5 - t * 0.5
            a0 = math.atan2((prev[1] - cy) / ry, (prev[0] - cx) / rx)
            a1 = math.atan2((nxt[1] - cy) / ry, (nxt[0] - cx) / rx)
            d = (a1 - a0 + math.pi) % (2 * math.pi) - math.pi
            if r.shape == "arc":
                # stay inside the arc's sweep (the connectors meet its end faces from outside it)
                sw = math.radians(r.d.get("sweep", 60))
                mid = math.radians(-90.0 + r.d.get("rot", 0))
                marg = min(sw * 0.25, 160.0 / max(rx, ry))

                def clamp(a):
                    off = (a - mid + math.pi) % (2 * math.pi) - math.pi
                    return mid + max(-sw / 2 + marg, min(sw / 2 - marg, off))
                a0, a1 = clamp(a0), clamp(a1)
                d = a1 - a0
            n = max(2, int(abs(math.degrees(d)) // 8))
            for k in range(n + 1):
                a = a0 + d * k / n
                add(cx + rx * math.cos(a), cy + ry * math.sin(a), r.z0, r.id)
            continue
        c = r.center()
        if r.depth(c[0], c[1]) <= 30.0 and r.polys:
            # concave room (arc...): nearest polygon centre
            best = None
            for p in r.polys:
                px, py = sum(q[0] for q in p) / len(p), sum(q[1] for q in p) / len(p)
                dd = math.hypot(px - prev[0], py - prev[1])
                if best is None or dd < best[0]:
                    best = (dd, px, py)
            c = (best[1], best[2])
        add(c[0], c[1], r.z0, r.id)
    return rooms, pts


# ---------------------------------------------------------------------------

class Runner(object):
    def __init__(self):
        os.makedirs(OUT, exist_ok=True)
        self.results = {}
        self.gen = self.script()
        self.wait_frames = 0
        self.wait_until = None
        self.busy = False
        self.done = False
        self.handle = unreal.register_slate_post_tick_callback(self.tick)

    def tick(self, dt):
        if self.busy or self.done:
            return
        self.busy = True
        try:
            self._tick(dt)
        finally:
            self.busy = False

    def _tick(self, dt):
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
        self.save()
        log("RESULTS " + json.dumps(self.results, ensure_ascii=False))
        try:
            if game_world() is not None:
                les.editor_request_end_play()
        except Exception:
            pass
        if os.environ.get("S0_TEST_QUIT", "1") == "1":
            unreal.SystemLibrary.quit_editor()

    def save(self):
        with open(os.path.join(OUT, "results.json"), "w", encoding="utf-8") as f:
            json.dump(self.results, f, indent=2, ensure_ascii=False)

    def shot(self, name, loc, rot, pawn=None):
        """Capture through the player's camera: put the pawn there and turn its view."""
        if pawn is not None:
            pawn.set_actor_location_and_rotation(loc, R(0, rot.yaw), False, True)
            ctrl = pawn.get_controller()
            if ctrl:
                ctrl.set_control_rotation(rot)
        yield ("frames", 45)
        unreal.AutomationLibrary.take_high_res_screenshot(RES[0], RES[1], os.path.join(OUT, name + ".png"))
        info = ""
        if pawn is not None:
            pc = pawn.get_controller()
            vt = pc.get_view_target() if pc else None
            info = " pawn %s view target %s" % (r0(pawn.get_actor_location()), label(vt) if vt else None)
        log("shot " + name + info)
        yield ("frames", 15)

    def room_views(self, L):
        """(name, local (x, y, z) of the pawn, view rotation) for the stage 0 captures."""
        R_ = dict(L.by_id)
        for r in L.extras:
            R_[r.id] = r
        out = []

        def box(rid):
            r = R_[rid]
            b = r.bbox
            return r, b, (b[0] + b[2]) * 0.5, (b[1] + b[3]) * 0.5

        def yaw_to(a, b):
            return math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
        # wake-up cabin: from the back wall towards its door
        r, b, cx, cy = box("c_o3")
        door = R_["conn_l55"].route_pts[0]
        p = (b[0] + 90.0, cy)
        out.append(("10_cabine_c_o3", (p[0], p[1], r.z0 + 100.0), R(-6, yaw_to(p, door))))
        # garden atrium: from the inner edge of ring2, looking across and down
        r, b, cx, cy = box("jardin")
        rr = R_["ring2"]
        p = (cx, b[3] + 150.0)
        out.append(("11_atrium_jardin", (p[0], p[1], rr.z0 + 100.0), R(-22, -90)))
        # panoramic lounge: from the back, towards the bay (north, -y)
        r, b, cx, cy = box("salon")
        out.append(("12_salon_panoramique", (cx, b[3] - 150.0, r.z0 + 100.0), R(2, -90)))
        # curved corridor: from its west end along the curve
        r, b, cx, cy = box("l_west")
        p0 = R_["conn_l52"].route_pts[0]
        p = (p0[0] + 150.0, p0[1])
        out.append(("13_couloir_courbe_l_west", (p[0], p[1], r.z0 + 100.0), R(-4, -20)))
        # dark technical deck: along t_cor
        r, b, cx, cy = box("t_cor")
        p = (b[0] + 160.0, (b[1] + b[3]) * 0.5 + 120.0)
        out.append(("14_pont_technique_t_cor", (p[0], p[1], r.z0 + 100.0), R(-4, -8)))
        r, b, cx, cy = box("t_ring")
        out.append(("15_pont_technique_t_ring", (b[2] - 200.0, cy + 600.0, r.z0 + 100.0), R(-4, -120)))
        # platform: along the screen doors, hall side
        r, b, cx, cy = box("quai")
        out.append(("16_quai_portes_palieres", (b[0] + 300.0, b[3] - 120.0, r.z0 + 100.0), R(-3, -8)))
        # tunnel: from the walkway end, into the loop
        r, b, cx, cy = box("secours")
        out.append(("17_tunnel_boucle", (b[2] - 150.0, cy, r.z0 + 100.0), R(-3, 0)))
        # from QuarterRoom1 towards stage 0 (through the west link)
        r, b, cx, cy = box("passer")
        out.append(("18_depuis_QR1_vers_passerelle", (-1700.0, 0.0, r.z0 + 100.0), R(-2, 180)))
        return out

    QUARTER_ZONES = ("Zone.Quarter.Tech", "Zone.Quarter.Deck1", "Zone.Quarter.Deck2", "Zone.Quarter.Deck3", "Zone.Quarter.Stairs")

    def cut_quarter_lights(self, w):
        """What a power incident does to the quarters' lamps (LightBase::SetEmergencyMode: plain lamps go
        dark, emergency / night lights come on), without touching the doors or the IncidentManager."""
        out = []
        try:
            lamps = actors_of(w, unreal.LightBase)
            for a in lamps:
                zt = a.get_editor_property("zone_type")
                zs = zt.export_text() if hasattr(zt, "export_text") else str(zt)
                if "Zone.Quarter." in zs and "Station" not in zs:
                    a.set_emergency_mode()
                    out.append(a)
            self.results["quarters_lights_cut"] = "%d of %d lamps" % (len(out), len(lamps))
        except Exception as e:
            self.results["quarters_lights_cut"] = "error %s" % e
        log("quarters lights cut %s" % self.results["quarters_lights_cut"])
        return out

    def restore_quarter_lights(self, w, lamps):
        try:
            for a in lamps:
                a.set_normal_mode()
        except Exception as e:
            log("restore quarters lights: %s" % e)

    def sweep(self, w, pts, pawn):
        ignore = [pawn] + actors_of(w, unreal.ShipDoor) + actors_of(w, unreal.Character)
        return _sweep_impl(w, pts, ignore)

    # ------------------------------------------------------------------
    def script(self):
        les.load_level(LEVEL)
        yield ("frames", 120)
        L = layout.build_layout()
        # Spawn at the PlayerStart (and, should the editor play from the camera, put the camera there too)
        try:
            ps = unreal.get_default_object(unreal.LevelEditorPlaySettings)
            ps.set_editor_property("last_executed_play_mode_location", unreal.PlayModeLocations.PLAY_LOCATION_DEFAULT_PLAYER_START)
        except Exception as e:
            log("play settings: %s" % e)
        eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        for a in eas.get_all_level_actors():
            if isinstance(a, unreal.PlayerStart):
                ues.set_level_viewport_camera_info(a.get_actor_location() + V(0, 0, 60), R(0, 0))
                log("editor camera at player start %s" % r0(a.get_actor_location()))
        log("begin play")
        les.editor_request_begin_play()
        # pawn position during the first frames (where does it spawn, where does it go?)
        self.early_track = []
        for _ in range(40):
            yield ("frames", 5)
            gw = game_world()
            pw = unreal.GameplayStatics.get_player_pawn(gw, 0) if gw else None
            if pw:
                cm = pw.get_component_by_class(unreal.CharacterMovementComponent)
                self.early_track.append((r0(pw.get_actor_location()), r0(pw.get_velocity()), str(cm.movement_mode).split(".")[-1].split(":")[0] if cm else None))
        w = game_world()
        log("game world %s" % w)
        pawn = unreal.GameplayStatics.get_player_pawn(w, 0) if w else None
        self.results["pawn"] = pawn.get_class().get_name() if pawn else None
        if pawn is None:
            self.results["error"] = "no player pawn (game world %s)" % w
            return
        diag = {}
        try:
            gm = unreal.GameplayStatics.get_game_mode(w)
            diag["game_mode"] = gm.get_class().get_path_name() if gm else None
            pc = pawn.get_controller()
            diag["controller"] = pc.get_class().get_name() if pc else None
            diag["view_target"] = label(pc.get_view_target()) if pc else None
            diag["input_enabled"] = bool(pawn.input_enabled()) if hasattr(pawn, "input_enabled") else None
            cmv = pawn.get_component_by_class(unreal.CharacterMovementComponent)
            if cmv:
                diag["movement_mode"] = str(cmv.movement_mode)
                diag["max_walk_speed"] = cmv.get_editor_property("max_walk_speed")
                diag["active"] = cmv.is_active()
            diag["velocity"] = r0(pawn.get_velocity())
            diag["hidden"] = pawn.is_hidden_ed() if hasattr(pawn, "is_hidden_ed") else None
            diag["player_starts"] = [r0(a.get_actor_location()) for a in actors_of(w, unreal.PlayerStart)]
            diag["pawns"] = [(label(a), r0(a.get_actor_location())) for a in actors_of(w, unreal.Pawn)][:10]
            diag["paused"] = unreal.GameplayStatics.is_game_paused(w)
            diag["time_dilation"] = unreal.GameplayStatics.get_global_time_dilation(w)
            types = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1, unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
            for a in actors_of(w, unreal.PlayerStart):
                hits = unreal.SystemLibrary.capsule_overlap_actors(w, a.get_actor_location(), 34.0, 88.0, types, None, [pawn]) or []
                diag["player_start_overlaps"] = [label(h) for h in hits]
            for fn in ("choose_player_start", "find_player_start"):
                try:
                    st = getattr(gm, fn)(pc) if fn == "choose_player_start" else gm.find_player_start(pc, "")
                    diag[fn] = (label(st), r0(st.get_actor_location())) if st else None
                except Exception as e:
                    diag[fn] = "error %s" % e
            if cmv:
                for prop in ("gravity_scale", "default_land_movement_mode", "movement_mode"):
                    try:
                        diag["cmv_" + prop] = str(cmv.get_editor_property(prop))
                    except Exception as e:
                        diag["cmv_" + prop] = "error %s" % e
                try:
                    diag["gravity_dir"] = r0(cmv.get_gravity_direction())
                except Exception as e:
                    diag["gravity_dir"] = "error %s" % e
                try:
                    base = pawn.get_movement_base()
                    diag["movement_base"] = base.get_owner().get_name() if base else None
                except Exception as e:
                    diag["movement_base"] = "error %s" % e
            caps0 = pawn.get_component_by_class(unreal.CapsuleComponent)
            if caps0:
                diag["capsule_collision"] = str(caps0.get_collision_enabled())
                diag["capsule_profile"] = str(caps0.get_collision_profile_name())
            parent = pawn.get_attach_parent_actor()
            diag["attached_to"] = label(parent) if parent else None
            diag["components"] = sorted(set(c.get_class().get_name() for c in pawn.get_components_by_class(unreal.ActorComponent)))
            diag["early_track"] = self.early_track
        except Exception as e:
            diag["error"] = str(e)
        # Collision of the generated floors / ceilings: traces in the cabin and on the platform
        traces = {}
        for rid in ("c_o3", "quai", "pal2"):
            rr = L.by_id[rid]
            cx, cy = rr.center()
            for name, z0, z1 in (("down", rr.z0 + 150.0, rr.z0 - 60.0), ("up", rr.z0 + 150.0, rr.z1 + 60.0)):
                hit = unreal.SystemLibrary.line_trace_single(w, V(*W(cx, cy, z0)), V(*W(cx, cy, z1)), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                                             True, [pawn], unreal.DrawDebugTrace.NONE, True)
                t = hit.to_tuple() if hit else None
                if t and t[0]:
                    traces["%s_%s" % (rid, name)] = {"z": round(t[4].z - build.ORIGIN[2], 1), "normal_z": round(t[7].z, 2),
                                                     "actor": label(t[9]) if t[9] else None, "start_penetrating": t[1]}
                else:
                    traces["%s_%s" % (rid, name)] = None
        diag["traces"] = traces
        caps = pawn.get_component_by_class(unreal.CapsuleComponent)
        if caps:
            diag["capsule"] = [caps.get_scaled_capsule_radius(), caps.get_scaled_capsule_half_height()]
        self.results["diag"] = diag
        log("diag %s" % diag)
        # teleport into the cabin and watch the pawn for 2 s
        cx, cy = L.by_id["c_o3"].center()
        dest = V(*W(cx, cy, L.by_id["c_o3"].z0 + 100.0))
        types = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1, unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
        self.results["teleport_dest_overlaps"] = [label(h) for h in unreal.SystemLibrary.capsule_overlap_actors(w, dest, 34.0, 88.0, types, None, [pawn]) or []]
        pawn.set_actor_location_and_rotation(dest, R(0, 0), False, True)
        track = []
        cm = pawn.get_component_by_class(unreal.CharacterMovementComponent)
        for _ in range(8):
            yield ("seconds", 0.25)
            pp = pawn.get_actor_location()
            track.append((round(pp.x - build.ORIGIN[0]), round(pp.y - build.ORIGIN[1]), round(pp.z - build.ORIGIN[2]),
                          r0(pawn.get_velocity()), str(cm.movement_mode).split(".")[-1].split(":")[0] if cm else None))
        self.results["teleport_track_z"] = track
        log("teleport track z %s" % track)
        r = L.by_id["c_o3"]
        p = pawn.get_actor_location()
        loc = (p.x - build.ORIGIN[0], p.y - build.ORIGIN[1], p.z - build.ORIGIN[2])
        self.results["start"] = {"world": r0(p), "in_c_o3": r.depth(loc[0], loc[1]) > 0 and r.z0 - 50 < loc[2] < r.z1}
        log("start %s" % self.results["start"])
        for c in self.shot("01_cabin_c_o3_start", p, R(-5, 0)):
            yield c
        # --- train before the repair --------------------------------------
        head = find(w, unreal.Actor, "S0_Station_Train_Head")
        panel = find(w, unreal.ShipPowerPanel, "PowerPanel")
        fol = head.get_component_by_class(unreal.SplineFollowerComponent) if head else None
        self.results["train_found"] = fol is not None
        if fol:
            d0 = fol.get_distance_along_spline()
            yield ("seconds", 4.0)
            nxt = fol.get_next_station()
            self.results["before_repair"] = {"power_cut": panel.is_power_cut() if panel else None,
                                             "state": str(fol.get_state()), "moved_cm_in_4s": round(abs(fol.get_distance_along_spline() - d0)),
                                             "next_station": label(nxt) if nxt else None}
            log("before repair %s" % self.results["before_repair"])
        phases = os.environ.get("S0_TEST_PHASES", "walk,train").split(",")
        self.results["phases"] = phases
        # --- walk -----------------------------------------------------------
        rooms, pts = route(L, "c_o3", "quai")
        if "walk" not in phases and "sweep" not in phases:
            pts = pts[:1]
        self.results["route_rooms"] = rooms
        legs = []
        x, y, z, _n = pts[0]
        # The real player pawn walks (it used to be pushed out by the collision of the Saturn mesh,
        # which enclosed the station; that collision is now off).
        pcx = pawn.get_controller()
        if pcx:
            ign = {}
            for fn in ("is_move_input_ignored", "is_look_input_ignored"):
                try:
                    ign[fn] = bool(getattr(pcx, fn)())
                except Exception as e:
                    ign[fn] = str(e)
            try:
                pcx.reset_ignore_input_flags()
                pcx.set_ignore_move_input(False)
            except Exception as e:
                ign["reset"] = str(e)
            try:
                ign["after"] = bool(pcx.is_move_input_ignored())
            except Exception:
                pass
            try:
                pawn.enable_input(pcx)
            except Exception as e:
                ign["enable_input"] = str(e)
            self.results["input"] = ign
            log("input %s" % ign)
        cmv = pawn.get_component_by_class(unreal.CharacterMovementComponent)

        def ground():
            # the player blueprint floats in MOVE_FALLING in this map (see diag): put it back on its feet
            if cmv:
                cmv.set_editor_property("gravity_scale", 1.0)
                cmv.set_movement_mode(unreal.MovementMode.MOVE_WALKING)
        if cmv:
            self.results["movement"] = {"gravity_scale": cmv.get_editor_property("gravity_scale"),
                                        "air_control": cmv.get_editor_property("air_control")}
            log("movement %s" % self.results["movement"])
        yield ("seconds", 0.5)
        for k in range(1, len(pts)):
            x, y, z, note = pts[k]
            tgt = V(*W(x, y, z))
            t_end = now(w) + 25.0
            last, last_t = pawn.get_actor_location(), now(w)
            stuck = False
            while True:
                p = pawn.get_actor_location()
                dx, dy = tgt.x - p.x, tgt.y - p.y
                if math.hypot(dx, dy) < 45.0:
                    break
                if now(w) > t_end:
                    stuck = True
                    break
                if now(w) - last_t > 3.0:
                    if (p - last).length() < 30.0:
                        stuck = True
                        break
                    last, last_t = p, now(w)
                d = math.hypot(dx, dy)
                ctrl = pawn.get_controller()
                if ctrl:
                    ctrl.set_control_rotation(R(0, math.degrees(math.atan2(dy, dx))))
                pawn.add_movement_input(V(dx / d, dy / d, 0.0), 1.0, True)
                yield ("frames", 1)
            p = pawn.get_actor_location()
            leg = {"to": note, "target": [round(x), round(y), round(z)], "reached": not stuck, "z": round(p.z - build.ORIGIN[2]),
                   "mode": str(cmv.movement_mode).split(".")[-1] if cmv else None}
            if stuck:
                leg["stuck_at"] = [round(p.x - build.ORIGIN[0]), round(p.y - build.ORIGIN[1]), round(p.z - build.ORIGIN[2])]
                pawn.set_actor_location_and_rotation(V(*W(x, y, z + 100.0)), R(0, 0), False, True)
                ground()
                yield ("seconds", 0.3)
            legs.append(leg)
            log("leg %d/%d %s %s" % (k, len(pts) - 1, note, "OK" if not stuck else "STUCK %s %s" % (leg["stuck_at"], leg["mode"])))
        if "walk" in phases:
            self.results["walk"] = {"legs": legs, "all_reached": all(l["reached"] for l in legs),
                                    "on_platform_z": round(pawn.get_actor_location().z - build.ORIGIN[2])}
            for c in self.shot("08_walk_arrived_platform", pawn.get_actor_location() + V(0, 0, 70), R(-5, 0), pawn):
                yield c
        self.save()
        if "sweep" in phases:
            self.results["sweep"] = self.sweep(w, pts, pawn)
            log("sweep %s" % {k: v for k, v in self.results["sweep"].items() if k != "problems"})
            for pr in self.results["sweep"]["problems"][:30]:
                log("sweep problem %s" % pr)
            self.save()
        if "shots" in phases:
            # BEFORE: the panel has cut the station and the line; cut the quarters' lights too (lights only:
            # doors and the walk are left alone) so the night lights show everywhere.
            ids = self.cut_quarter_lights(w)
            yield ("seconds", 1.5)
            for (name, loc, rot) in self.room_views(L):
                for c in self.shot(name + "_avant", V(*W(*loc)), rot, pawn):
                    yield c
            self.restore_quarter_lights(w, ids)
            yield ("seconds", 1.0)
        q = L.by_id["quai"]
        plat = V(*W(q.bbox[0] + 1500.0, q.bbox[1] + 150.0, q.z0 + 100.0))
        # --- repair: Interact on the panel ----------------------------------
        if fol and panel and "train" in phases:
            for c in self.shot("02_platform_train_waiting", plat, R(-3, 15), pawn):
                yield c
            po = L.by_id["poste"]
            for c in self.shot("03_power_panel", V(*W((po.bbox[0] + po.bbox[2]) * 0.5, po.bbox[1] + 260.0, po.z0 + 100.0)), R(-15, -90), pawn):
                yield c
            how = "interact"
            try:
                panel.interact(pawn)
            except Exception as e:
                how = "repair (%s)" % e
                panel.repair()
            yield ("seconds", 1.0)
            self.results["repair"] = {"how": how, "power_cut_after": panel.is_power_cut()}
            log("repair %s" % self.results["repair"])
            events, last_state, stops = [], None, []
            t0 = now(w)
            shot_tech = shot_leave = False
            pawn.set_actor_location_and_rotation(plat, R(0, 15), False, True)
            while now(w) - t0 < 240.0:
                st = str(fol.get_state())
                if st != last_state:
                    nxt = fol.get_next_station()
                    events.append([round(now(w) - t0, 1), st.split(".")[-1], label(nxt) if nxt else None, round(fol.get_distance_along_spline())])
                    log("train %s" % events[-1])
                    last_state = st
                    if "DOORS_OPENING" in st.upper():
                        stops.append(label(nxt) if nxt else "?")
                        if nxt and "Technique" in label(nxt) and not shot_tech:
                            shot_tech = True
                            hl = head.get_actor_location()
                            for c in self.shot("05_technique_platform_train", hl + V(1800.0, -720.0, 60.0), R(-5, 160), pawn):
                                yield c
                            for c in self.shot("06_secret_works_corner", V(*W(-3100.0, info_yr(L) - 650.0, L.by_id["secours"].z0 + 100.0)), R(-10, 180), pawn):
                                yield c
                            pawn.set_actor_location_and_rotation(plat, R(0, 15), False, True)
                        if len(stops) >= 2 and "Quartiers" in stops[-1]:
                            break
                    if "ACCELERATING" in st.upper() and not shot_leave:
                        shot_leave = True
                        for c in self.shot("04_train_leaving", V(*W(q.bbox[2] - 600.0, q.bbox[1] + 200.0, q.z0 + 120.0)), R(-3, 180), pawn):
                            yield c
                yield ("seconds", 0.25)
            self.results["train_after_repair"] = {"events": events, "stops": stops,
                                                  "went_round": len(stops) >= 2 and "Technique" in " ".join(stops) and "Quartiers" in stops[-1],
                                                  "seconds": round(now(w) - t0, 1)}
            self.save()
            yield ("seconds", 3.0)
            for c in self.shot("07_train_back_doors_open", plat, R(-3, 15), pawn):
                yield c
        if "shots" in phases:
            # AFTER the repair: same points, normal lighting back; then Saturn from the lounge bay
            self.results["power_cut_at_after_shots"] = panel.is_power_cut() if panel else None
            for (name, loc, rot) in self.room_views(L):
                for c in self.shot(name + "_apres", V(*W(*loc)), rot, pawn):
                    yield c
            sal = L.by_id["salon"]
            eye = W((sal.bbox[0] + sal.bbox[2]) * 0.5, sal.bbox[1] + 420.0, sal.z0 + 160.0)
            sat = None
            for a in actors_of(w, unreal.StaticMeshActor):
                m = a.static_mesh_component.static_mesh
                if m and "saturn" in m.get_name().lower():
                    sat = a.get_actor_location()
            rot = R(4, -90)
            if sat is not None:
                dx, dy, dz = sat.x - eye[0], sat.y - eye[1], sat.z - eye[2]
                # the planet spans ~100 degrees from here: frame its lit western limb
                rot = R(math.degrees(math.atan2(dz, math.hypot(dx, dy))) + 4.0, math.degrees(math.atan2(dy, dx)) - 30.0)
            self.results["saturn_view"] = {"eye": [round(v) for v in eye], "rot": [round(rot.pitch, 1), round(rot.yaw, 1)]}
            for c in self.shot("19_salon_vue_saturne", V(*eye), rot, pawn):
                yield c
        les.editor_request_end_play()
        yield ("frames", 60)


STEP = 25.0        # sweep step (cm)
MAX_STEP_UP = 45.0  # CharacterMovement MaxStepHeight
CAP_R, CAP_H = 34.0, 88.0


def _floor(w, x, y, zfeet, ignore):
    """Floor height under (x, y) reachable from feet at zfeet (step up to MAX_STEP_UP), or None."""
    hit = unreal.SystemLibrary.line_trace_single(w, V(x, y, zfeet + MAX_STEP_UP + 5.0), V(x, y, zfeet - 400.0),
                                                 unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, ignore, unreal.DrawDebugTrace.NONE, True)
    t = hit.to_tuple() if hit else None
    if t and t[0] and t[7].z > 0.6:
        return t[4].z, (label(t[9]) if t[9] else None)
    return None


def _sweep_impl(w, pts, ignore):
    """Walks a capsule along the waypoints: floor found under each step, no rise above the step height,
    nothing blocking the capsule between steps. ShipDoors are ignored (they open for the player)."""
    problems = []
    x, y, z, _n = pts[0]
    p0 = W(x, y, z)
    f = _floor(w, p0[0], p0[1], p0[2], ignore)
    zf = f[0] if f else p0[2]
    steps = 0
    max_rise = 0.0
    for k in range(1, len(pts)):
        tx, ty, tz, note = pts[k]
        tw = W(tx, ty, tz)
        cx, cy = p0[0], p0[1]
        d = math.hypot(tw[0] - cx, tw[1] - cy)
        n = max(1, int(d // STEP))
        for i in range(1, n + 1):
            nx = cx + (tw[0] - cx) * i / n
            ny = cy + (tw[1] - cy) * i / n
            f = _floor(w, nx, ny, zf, ignore)
            if f is None:
                problems.append({"leg": k, "to": note, "at": [round(nx - build.ORIGIN[0]), round(ny - build.ORIGIN[1]), round(zf - build.ORIGIN[2])],
                                 "why": "no floor within a step (wall face or a rise > 45 cm)"})
                break
            nz = f[0]
            rise = nz - zf
            max_rise = max(max_rise, rise)
            a = V(p0[0] if i == 1 else px, p0[1] if i == 1 else py, zf + CAP_H + 2.0)
            b = V(nx, ny, max(zf, nz) + CAP_H + 2.0)
            hit = unreal.SystemLibrary.capsule_trace_single(w, a, b, CAP_R - 2.0, CAP_H - 1.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                                            True, ignore, unreal.DrawDebugTrace.NONE, True)
            t = hit.to_tuple() if hit else None
            if t and t[0]:
                problems.append({"leg": k, "to": note, "at": [round(nx - build.ORIGIN[0]), round(ny - build.ORIGIN[1]), round(nz - build.ORIGIN[2])],
                                 "why": "capsule blocked by %s" % (label(t[9]) if t[9] else "?")})
                break
            px, py = nx, ny
            zf = nz
            steps += 1
        # continue from the waypoint whatever happened (one problem per leg)
        p0 = tw
        f = _floor(w, tw[0], tw[1], tw[2] + 10.0, ignore)
        zf = f[0] if f else tw[2]
    return {"steps": steps, "max_rise_cm": round(max_rise, 1), "legs": len(pts) - 1, "problem_count": len(problems),
            "end_z": round(zf - build.ORIGIN[2]), "problems": problems}


def info_yr(L):
    v = L.by_id["voie"]
    return (v.bbox[1] + v.bbox[3]) * 0.5 + 2.0 * build.LOOP_R


_runner = None


def start():
    global _runner
    _runner = Runner()

