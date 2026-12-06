"""Stage 0 layout: turns plan v3 (Docs/Quarters/plan-v3-etape0.json) into build instructions.

Plain Python, no Unreal import: run `python layout.py` outside the editor to get a report and a
preview (preview.py). Everything is in local centimetres (plan metres x 100), relative to the
L_QuarterRoom1 instance; build.py adds the world origin.

Rules (see Docs/Quarters/etape0-builder.md):
- Each built room has walls whose finished face sits INSET cm inside its outline, 20 cm thick:
  two rooms sharing a boundary meet back to back, never overlap.
- Openings are made by small "door" volumes straddling the boundary (or connector corridors when
  the plan leaves a gap between linked rooms): any wall piece deeper than OVERLAP cm inside another
  room loses the height both rooms share. Same rule merges rooms the plan draws overlapping.
- Floors and ceilings are exact polygons (fans / strips), built as meshes: no holes, no overhang.
"""
import json
import math
import os

from . import geom

DECK_Z = {"pg": -1000.0, "p0": -500.0, "p1": 0.0, "p2": 500.0, "p3": 1000.0}
DECK_ORDER = ["pg", "p0", "p1", "p2", "p3"]
INSET = 20.0          # wall face inside the outline
OVERLAP = 32.0        # depth (cm) beyond which a wall piece is "inside" another room
COINCIDENT = 8.0      # depth range (COINCIDENT, OVERLAP] = same boundary line
DOOR_W = 260.0        # clear width of connectors / door gaps
DOOR_H = 280.0
FRAME_LEN = 400.0     # Galaxy Door_B frame
STAIR_DECK = 500.0

SKIP_TYPES = ("conduit", "echelle", "existant")
SHAFT_TYPES = ("ascenseur", "escalier")

# Deviations from the plan, all small, each explained in the doc.
ADJUST = {
    # The QuarterRoom1 west door (round Door_A) is centred on y = 0: bend the glass tube onto it.
    "passer": {"dy": 580.0},
    # The open stair of the lounge rises along the window to the mezzanine's south edge (the plan
    # puts it under the mezzanine floor).
    "esc_sal": {"x": -9700.0, "y": -3600.0, "w": 400.0, "h": 800.0},
}


def _f(v):
    return float(v) * 100.0


class Room(object):
    def __init__(self, d, deck, idx):
        self.d = d
        self.id = d["id"]
        self.idx = idx
        self.deck = deck
        self.type = d.get("type", "")
        self.shape = d.get("shape", "rect")
        self.stage = d.get("stage", 0) or 0
        self.cramped = d.get("cramped") or 0
        self.light = d.get("light") or "lampe"
        self.span = d.get("span", 1) or 1
        self.skylight = bool(d.get("skylight"))
        self.name = d.get("name", self.id)
        self.z0 = DECK_Z[deck]
        adj = ADJUST.get(self.id, {})
        self.x = adj.get("x", _f(d["x"]))
        self.y = adj.get("y", _f(d["y"])) + adj.get("dy", 0.0)
        self.w = adj.get("w", _f(d["w"]))
        self.h = adj.get("h", _f(d["h"]))
        self.built = self.stage < 1 and self.type not in SKIP_TYPES and not d.get("_skip")
        self.height = self._height()
        self.loops, self.polys = self._shape()
        xs = [p[0] for l in self.loops for p in l]
        ys = [p[1] for l in self.loops for p in l]
        self.bbox = (min(xs), min(ys), max(xs), max(ys))
        self.no_walls = False
        self.no_ceiling = False
        self.glass_ceiling = self.skylight
        self.landings = None      # shafts: {deck: [rects]} where a door may open
        self.floor_holes = []     # rects removed from the floor (stair openings)

    # -- geometry -------------------------------------------------------
    def _height(self):
        if self.type in SHAFT_TYPES:
            return self.span * STAIR_DECK
        if self.span > 1:
            return self.span * STAIR_DECK - 150.0
        if self.type in ("voie",):
            return 600.0
        if self.type in ("gare", "hall") and self.deck == "pg":
            return 450.0
        c = self.cramped
        return {3: 300.0, 2: 330.0, 1: 360.0}.get(c, 420.0)

    @property
    def z1(self):
        return self.z0 + self.height

    def _shape(self):
        x0, y0, x1, y1 = self.x, self.y, self.x + self.w, self.y + self.h
        cx, cy = (x0 + x1) * 0.5, (y0 + y1) * 0.5
        s = self.shape
        if s == "rect":
            loop = geom.rect_pts(x0, y0, x1, y1)
            return [loop], [loop]
        if s == "chamfer":
            c = min(min(self.w, self.h) * 0.2, 400.0)
            loop = geom.chamfer_pts(x0, y0, x1, y1, c)
            return [loop], [loop]
        if s == "round":
            r = min(self.w, self.h) * 0.3
            loop = geom.ccw(geom.rounded_pts(x0, y0, x1, y1, r))
            return [loop], [loop]
        if s == "ellipse":
            loop = geom.ccw(geom.ellipse_pts(cx, cy, self.w * 0.5, self.h * 0.5))
            return [loop], [loop]
        t = _f(self.d.get("t", 3))
        if s == "ring":
            rx, ry = self.w * 0.5, self.h * 0.5
            outer = geom.ellipse_pts(cx, cy, rx, ry)
            n = len(outer)
            inner = [(cx + (rx - t) * math.cos(2 * math.pi * i / n), cy + (ry - t) * math.sin(2 * math.pi * i / n)) for i in range(n)]
            polys = [[outer[i], outer[(i + 1) % n], inner[(i + 1) % n], inner[i]] for i in range(n)]
            return [geom.ccw(outer), list(reversed(geom.ccw(inner)))], polys
        if s == "arc":
            rx, ry = self.w * 0.5, self.h * 0.5
            sweep = math.radians(self.d.get("sweep", 60))
            mid = math.radians(-90.0 + self.d.get("rot", 0))
            a0, a1 = mid - sweep / 2, mid + sweep / 2
            outer = geom.ellipse_pts(cx, cy, rx, ry, a0, a1, closed=False)
            n = len(outer) - 1
            inner = [(cx + (rx - t) * math.cos(a0 + (a1 - a0) * i / n), cy + (ry - t) * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n + 1)]
            loop = geom.ccw(outer + list(reversed(inner)))
            polys = [[outer[i], outer[i + 1], inner[i + 1], inner[i]] for i in range(n)]
            return [loop], polys
        if s == "poly":
            loop = geom.ccw(self.d["_pts"])
            return [loop], [loop]
        raise ValueError("shape %s" % s)

    def depth(self, x, y):
        return geom.depth(x, y, self.loops)

    def near(self, x0, y0, x1, y1, pad=60.0):
        b = self.bbox
        return not (x1 < b[0] - pad or x0 > b[2] + pad or y1 < b[1] - pad or y0 > b[3] + pad)

    def center(self):
        b = self.bbox
        return ((b[0] + b[2]) * 0.5, (b[1] + b[3]) * 0.5)

    def area(self):
        return sum(abs(geom.signed_area(p)) for p in self.polys)


class Layout(object):
    def __init__(self, plan):
        self.plan = plan
        self.rooms = []
        self.by_id = {}
        self.notes = []
        self.problems = []
        self.extras = []          # door volumes and connectors (also Room objects)
        self.doors = []           # AShipDoor placements
        self.frames = []          # frame cuts: dict(p, n, z, rooms, locked, label)
        self.open_edges = []      # (roomA, roomB, zb, zt): shared boundary opened
        self.railings = []        # (a, b, z, room)
        self.stairs = []          # flights
        self.glass = []           # window segments
        self.marks = []
        self.walls = []
        self.floors = []          # dict(room, z, polys, kind)
        self.merged = []          # linked rooms the plan draws overlapping (opened by the overlap rule)
        idx = 0
        for deck in plan["decks"]:
            for r in deck["rooms"]:
                room = Room(r, deck["id"], idx)
                idx += 1
                self.rooms.append(room)
                self.by_id[room.id] = room
            for w in deck.get("wins", []):
                self.glass.append(dict(w, deck=deck["id"]))
            for m in deck.get("marks", []):
                self.marks.append(dict(m, deck=deck["id"]))
        self._special()

    # ------------------------------------------------------------------
    def _special(self):
        R = self.by_id
        # The garden: a 15 m shaft under a glass dome. The rings around it carry glass railings.
        j = R["jardin"]
        j.no_walls = True
        j.glass_ceiling = True
        for rid in ("ring2", "ring3"):
            R[rid].hole_railing = True
        # ring1 is on the garden floor: its inner edge is open onto the garden (no wall, no railing).
        R["ring1"].inner_open = True
        # The dome caps the shaft at the top ring's ceiling.
        j.height = R["ring3"].z1 - j.z0
        # Mezzanine inside the double-height lounge: no ceiling of its own.
        R["mezz"].no_ceiling = True
        # Stair shafts: where doors may open on each deck (landing bands), and floor layout.
        e = R["esc"]
        e.landings = {}
        for dk in DECK_ORDER:
            e.landings[dk] = [(e.x, e.y + e.h - 220.0, e.x + e.w, e.y + e.h)]
        q = R["esc_q"]
        q.landings = {"pg": [(q.x, q.y + q.h - 120.0, q.x + q.w, q.y + q.h + 40.0)],
                      "p0": [(q.x, q.y - 40.0, q.x + q.w, q.y + 120.0)]}
        s = R["esc_sal"]
        s.landings = {"p1": [(s.x, s.y + s.h - 100.0, s.x + s.w, s.y + s.h)]}
        for rid in ("asc_a", "asc_b"):
            a = R[rid]
            a.landings = {dk: [a.bbox] for dk in DECK_ORDER}
        # Not built at stage 0 even though stage 0: spiral stair too tight for a walkable flight.
        R["col_ref"].built = False
        self.notes.append("col_ref (escalier en colimaçon 4x4 m) non construit : trop étroit pour une volée praticable ; porte condamnée.")
        # The track and the emergency walkway share the tunnel.
        v = R["voie"]
        v.z0 = DECK_Z["pg"] - 100.0
        v.height = 600.0
        R["secours"].height = 500.0

    # ------------------------------------------------------------------
    def built(self):
        return [r for r in self.rooms + self.extras if r.built]

    def deck_of_link(self, a, b):
        """The deck where the opening between a and b is: the non-shaft room's deck."""
        if a.type in SHAFT_TYPES and b.type not in SHAFT_TYPES:
            return b.deck
        if b.type in SHAFT_TYPES and a.type not in SHAFT_TYPES:
            return a.deck
        return a.deck if a.deck == b.deck else None

    def boundary_samples(self, room, step=25.0):
        out = []
        for loop in room.loops:
            pts, _ = geom.sample_loop(loop, step)
            out += [(p[0], p[1]) for p in pts]
        return out

    def in_landing(self, room, deck, x, y, pad=40.0):
        if not room.landings:
            return True
        for (x0, y0, x1, y1) in room.landings.get(deck, []):
            if x0 - pad <= x <= x1 + pad and y0 - pad <= y <= y1 + pad:
                return True
        return False

    def contact(self, a, b, deck):
        """Longest run of a's outline lying on b's outline. Returns (P, length, straight, normal_into_b)
        or None. Overlapping rooms return ('overlap')."""
        sa = self.boundary_samples(a)
        run, best = [], []
        deep = 0
        for (x, y) in sa:
            d = b.depth(x, y)
            ok = abs(d) < 35.0 and self.in_landing(a, deck, x, y) and self.in_landing(b, deck, x, y)
            if d > 60.0:
                deep += 1
            if ok:
                run.append((x, y))
            else:
                if len(run) > len(best):
                    best = run
                run = []
        if len(run) > len(best):
            best = run
        if deep > 8 and len(best) < 4:
            return "overlap"
        if len(best) < 4:
            return None
        L = 25.0 * (len(best) - 1)
        P = best[len(best) // 2]
        a0, a1 = best[0], best[-1]
        straight = all(geom.seg_dist(p[0], p[1], a0[0], a0[1], a1[0], a1[1])[0] < 6.0 for p in best)
        # normal from a into b: perpendicular to the run, pointing where b's depth grows
        tx, ty = a1[0] - a0[0], a1[1] - a0[1]
        tl = math.hypot(tx, ty) or 1.0
        nx, ny = -ty / tl, tx / tl
        if b.depth(P[0] + nx * 50.0, P[1] + ny * 50.0) < b.depth(P[0] - nx * 50.0, P[1] - ny * 50.0):
            nx, ny = -nx, -ny
        return (P, L, straight, (nx, ny))

    def closest(self, a, b, deck):
        sa = [p for p in self.boundary_samples(a, 40.0) if self.in_landing(a, deck, p[0], p[1], 0.0)]
        sb = [p for p in self.boundary_samples(b, 40.0) if self.in_landing(b, deck, p[0], p[1], 0.0)]
        best = None
        for p in sa:
            for q in sb:
                d = (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2
                if best is None or d < best[0]:
                    best = (d, p, q)
        return best

    def add_volume(self, rid, pts, deck, z0, height, base, kind="door", light=None, cramped=None):
        d = {"id": rid, "type": "couloir", "shape": "poly", "x": 0, "y": 0, "w": 0, "h": 0, "_pts": pts,
             "light": light or base.light, "cramped": base.cramped if cramped is None else cramped, "span": 1}
        r = Room(d, deck, 1000 + len(self.extras))
        r.z0 = z0
        r.height = height
        r.kind = kind
        r.name = rid
        self.extras.append(r)
        return r

    # ------------------------------------------------------------------
    def links(self):
        R = self.by_id
        for ln in self.plan["links"]:
            a, b = R.get(ln["a"]), R.get(ln["b"])
            if a is None or b is None:
                self.problems.append("lien %s : salle inconnue" % ln["id"])
                continue
            kind = ln.get("kind", "porte")
            gated = (ln.get("stage", 0) or 0) >= 1 or kind in ("verrou", "raccourci")
            deck = self.deck_of_link(a, b)
            if deck is None:
                self.notes.append("lien %s (%s -> %s, %s) entre ponts sans escalier : non construit (trappe/échelle des étapes suivantes)." % (ln["id"], a.id, b.id, kind))
                continue
            if b.type == "existant" or a.type == "existant":
                self.notes.append("lien %s vers QuarterRoom1 : dépend de la porte ouest de QR1 (instance non modifiée)." % ln["id"])
                continue
            if not a.built and not b.built:
                continue
            # Elevators are out of order at stage 0: closed landing doors, no open shaft.
            if not a.built or not b.built or gated or a.id.startswith("asc_") or b.id.startswith("asc_"):
                self.locked_door(a, b, deck, ln)
                continue
            if kind in ("conduit",):
                continue
            self.open_link(a, b, deck, ln)

    def open_link(self, a, b, deck, ln):
        kind = ln.get("kind", "porte")
        c = self.contact(a, b, deck)
        z0 = DECK_Z[deck]
        if c == "overlap":
            self.merged.append((a.id, b.id))
            return
        if c is not None:
            P, L, straight, n = c
            if kind == "porte" and straight and L >= FRAME_LEN + 40.0 and min(a.height, b.height) >= 320.0:
                self.frames.append({"p": P, "n": n, "z": z0, "rooms": (a.id, b.id), "locked": False, "label": ln["id"],
                                    "zone_room": a.id})
                return
            if kind == "passage":
                W = max(DOOR_W, min(L - 60.0, 600.0))
                H = max(DOOR_H, min(self.top_at(a, deck), self.top_at(b, deck)) - z0) if W > 400.0 else DOOR_H
            else:
                W = max(DOOR_W - 60.0, min(L - 60.0, DOOR_W))
                H = DOOR_H
            if L < 160.0:
                c = None
            else:
                self.door_volume(a, b, deck, P, n, W, H, ln["id"])
                return
        # No usable contact: a connector corridor between the closest points.
        best = self.closest(a, b, deck)
        if best is None:
            self.problems.append("lien %s %s-%s : pas de point de contact" % (ln["id"], a.id, b.id))
            return
        dist = math.sqrt(best[0])
        if dist > 1600.0:
            self.problems.append("lien %s %s-%s : salles à %.1f m, connecteur trop long" % (ln["id"], a.id, b.id, dist / 100))
            return
        self.connector(a, b, deck, best[1], best[2], ln)

    def top_at(self, r, deck):
        return r.z1

    def door_volume(self, a, b, deck, P, n, W, H, label):
        """A thin volume straddling the boundary: opens both walls over W x H."""
        nx, ny = n
        tx, ty = -ny, nx
        d = 70.0
        pts = [(P[0] - tx * W / 2 - nx * d, P[1] - ty * W / 2 - ny * d), (P[0] + tx * W / 2 - nx * d, P[1] + ty * W / 2 - ny * d),
               (P[0] + tx * W / 2 + nx * d, P[1] + ty * W / 2 + ny * d), (P[0] - tx * W / 2 + nx * d, P[1] - ty * W / 2 + ny * d)]
        z0 = DECK_Z[deck]
        v = self.add_volume("door_" + label, pts, deck, z0, H, a, kind="door")
        v.no_walls = True
        v.no_ceiling = H >= min(a.height, b.height) - 1.0
        v.links = (a.id, b.id)

    def connector(self, a, b, deck, pa, pb, ln):
        dx, dy = pb[0] - pa[0], pb[1] - pa[1]
        width = DOOR_W + 2 * INSET
        ext = 70.0
        if abs(dx) >= abs(dy):
            yc = (pa[1] + pb[1]) * 0.5
            xa, xb = min(pa[0], pb[0]) - ext, max(pa[0], pb[0]) + ext
            pts = geom.rect_pts(xa, yc - width / 2, xb, yc + width / 2)
        else:
            xc = (pa[0] + pb[0]) * 0.5
            ya, yb = min(pa[1], pb[1]) - ext, max(pa[1], pb[1]) + ext
            pts = geom.rect_pts(xc - width / 2, ya, xc + width / 2, yb)
        z0 = DECK_Z[deck]
        h = min(320.0, a.height if a.type not in SHAFT_TYPES else 320.0, b.height if b.type not in SHAFT_TYPES else 320.0)
        h = max(h, 300.0)
        crampd = max(a.cramped or 0, b.cramped or 0)
        light = a.light if a.type not in SHAFT_TYPES else b.light
        v = self.add_volume("conn_" + ln["id"], pts, deck, z0, h, a, kind="connector", light=light, cramped=crampd)
        v.links = (a.id, b.id)
        v.open_ends = True
        self.notes.append("connecteur %s (%s -> %s) : %.1f m" % (ln["id"], a.id, b.id, math.hypot(dx, dy) / 100))

    def locked_door(self, a, b, deck, ln):
        """A closed, locked door on the built side: the promise of a later stage."""
        host, other = (a, b) if a.built else (b, a)
        if not host.built:
            return
        c = self.contact(host, other, deck)
        if c in (None, "overlap"):
            best = self.closest(host, other, deck)
            if best is None:
                return
            P = best[1]
            # find the host edge direction at P: normal toward 'other'
            q = best[2]
            n = (q[0] - P[0], q[1] - P[1])
            L = math.hypot(*n) or 1.0
            n = (n[0] / L, n[1] / L)
            straight = True
        else:
            P, L, straight, n = c
        self.frames.append({"p": P, "n": n, "z": DECK_Z[deck], "rooms": (host.id, other.id if other.built else None),
                            "locked": True, "label": ln["id"], "zone_room": host.id, "soft": c in (None, "overlap") or not straight})

    # ------------------------------------------------------------------
    def open_edges_list(self):
        R = self.by_id
        # Platform edge and walkway edge stay open above the track bed's side wall.
        self.open_edges.append(("voie", "quai", DECK_Z["pg"], DECK_Z["pg"] + R["quai"].height))
        self.open_edges.append(("voie", "secours", DECK_Z["pg"], DECK_Z["pg"] + R["secours"].height))
        self.open_edges.append(("quai", "voie", DECK_Z["pg"], DECK_Z["pg"] + R["quai"].height))
        self.open_edges.append(("secours", "voie", DECK_Z["pg"], DECK_Z["pg"] + R["secours"].height))
        self.open_edges.append(("hall_g", "quai", DECK_Z["pg"], DECK_Z["pg"] + R["hall_g"].height))
        self.open_edges.append(("quai", "hall_g", DECK_Z["pg"], DECK_Z["pg"] + R["hall_g"].height))

    # ------------------------------------------------------------------
    def wall_pieces(self, room):
        """Face segments of a room's walls with their open z-intervals removed.

        Returns list of dict(a, b, n, z0, z1, kind) - kind 'wall' or 'railing'."""
        out = []
        if room.no_walls:
            return out
        others = [r for r in self.built() if r is not room]
        loops = room.loops
        for li, loop in enumerate(loops):
            is_hole = li > 0
            if is_hole and getattr(room, "inner_open", False):
                continue
            for (a, b, n) in geom.offset_loop(loop, INSET):
                if getattr(room, "open_ends", False) and self._is_end(room, a, b):
                    continue
                L = math.hypot(b[0] - a[0], b[1] - a[1])
                if L < 2.0:
                    continue
                cand = [r for r in others if r.near(min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1]))
                        and r.z0 < room.z1 and r.z1 > room.z0]
                cuts = self._split_params(a, b, cand)
                for (t0, t1) in zip(cuts[:-1], cuts[1:]):
                    if (t1 - t0) * L < 1.0:
                        continue
                    pa = (a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0)
                    pb = (a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1)
                    mx, my = (pa[0] + pb[0]) * 0.5, (pa[1] + pb[1]) * 0.5
                    zs = [(room.z0, room.z1)]
                    rail = None
                    for r in cand:
                        dep = r.depth(mx, my)
                        if dep > OVERLAP or (dep > COINCIDENT and self._yields(room, r)):
                            lo, hi = max(room.z0, r.z0), min(room.z1, r.z1)
                            zs = _subtract(zs, lo, hi)
                            if r.z0 < room.z0 - 50.0 and dep > OVERLAP and r.kind_floor():
                                rail = room.z0
                    for (oa, ob, zb, zt) in self.open_edges:
                        if oa == room.id:
                            r = self.by_id[ob]
                            if abs(r.depth(mx, my)) < INSET + 15.0:
                                zs = _subtract(zs, zb, zt)
                    if is_hole and getattr(room, "hole_railing", False):
                        zs = []
                        rail = room.z0
                    for (z0, z1) in zs:
                        if z1 - z0 > 2.0:
                            out.append({"a": pa, "b": pb, "n": n, "z0": z0, "z1": z1, "kind": "wall", "room": room.id})
                    if rail is not None:
                        out.append({"a": pa, "b": pb, "n": n, "z0": rail, "z1": rail + 110.0, "kind": "railing", "room": room.id})
        return out

    def _is_end(self, room, a, b):
        """Connector ends (the short sides) carry no wall."""
        b0 = room.bbox
        w, h = b0[2] - b0[0], b0[3] - b0[1]
        if w >= h:
            return abs(a[0] - b[0]) < 1.0
        return abs(a[1] - b[1]) < 1.0

    def _yields(self, room, other):
        """On a shared boundary line, which wall goes: the one whose height range is inside the other's."""
        inside = other.z0 <= room.z0 + 1.0 and other.z1 >= room.z1 - 1.0
        if not inside:
            return False
        same = abs(other.z0 - room.z0) < 1.0 and abs(other.z1 - room.z1) < 1.0
        if same:
            return room.idx > other.idx
        return True

    def _split_params(self, a, b, cand):
        ts = {0.0, 1.0}
        for r in cand:
            prev = None
            N = 24
            vals = []
            for i in range(N + 1):
                t = i / N
                x, y = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
                vals.append((t, r.depth(x, y)))
            for th in (COINCIDENT, OVERLAP):
                for (t0, d0), (t1, d1) in zip(vals[:-1], vals[1:]):
                    if (d0 > th) != (d1 > th):
                        lo, hi = t0, t1
                        for _ in range(14):
                            m = (lo + hi) * 0.5
                            x, y = a[0] + (b[0] - a[0]) * m, a[1] + (b[1] - a[1]) * m
                            if (r.depth(x, y) > th) == (d0 > th):
                                lo = m
                            else:
                                hi = m
                        ts.add((lo + hi) * 0.5)
        return sorted(ts)

    # ------------------------------------------------------------------
    def frame_cuts(self):
        """Wall pieces near a frame are replaced: returns list of frames with their host rooms."""
        return self.frames

    def apply_frames(self, pieces):
        out = []
        for p in pieces:
            replaced = False
            for f in self.frames:
                if p["room"] not in f["rooms"] or f.get("soft") and f["rooms"][1] is None and p["room"] != f["rooms"][0]:
                    continue
                if p["kind"] != "wall" or p["z0"] > f["z"] + 1.0 or p["z1"] < f["z"] + 300.0:
                    continue
                d, _ = geom.seg_dist(f["p"][0], f["p"][1], p["a"][0], p["a"][1], p["b"][0], p["b"][1])
                if d > INSET + 25.0:
                    continue
                # split p around the frame span along its own direction
                ax, ay = p["a"]
                bx, by = p["b"]
                L = math.hypot(bx - ax, by - ay)
                ux, uy = (bx - ax) / L, (by - ay) / L
                s = (f["p"][0] - ax) * ux + (f["p"][1] - ay) * uy
                s0, s1 = s - FRAME_LEN / 2, s + FRAME_LEN / 2
                if s1 <= 0 or s0 >= L:
                    continue
                replaced = True

                def pt(v):
                    return (ax + ux * v, ay + uy * v)
                if s0 > 1.0:
                    out.append(dict(p, a=pt(0.0), b=pt(s0)))
                if s1 < L - 1.0:
                    out.append(dict(p, a=pt(s1), b=pt(L)))
                fa, fb = pt(max(0.0, s0)), pt(min(L, s1))
                out.append(dict(p, a=fa, b=fb, z0=f["z"], z1=f["z"] + 300.0, kind="frame", frame=f["label"], host=f["rooms"][0]))
                if p["z1"] > f["z"] + 301.0:
                    out.append(dict(p, a=fa, b=fb, z0=f["z"] + 300.0, z1=p["z1"]))
                if p["z0"] < f["z"] - 1.0:
                    out.append(dict(p, a=fa, b=fb, z0=p["z0"], z1=f["z"]))
                break
            if not replaced:
                out.append(p)
        return out

    def apply_glass(self, pieces):
        out = []
        for p in pieces:
            if p["kind"] != "wall":
                out.append(p)
                continue
            r = self.by_id.get(p["room"])
            mx, my = (p["a"][0] + p["b"][0]) * 0.5, (p["a"][1] + p["b"][1]) * 0.5
            hit = None
            for w in self.glass:
                if r is None or w["deck"] != r.deck:
                    continue
                d, t = geom.seg_dist(mx, my, _f(w["x1"]), _f(w["y1"]) + (ADJUST.get("passer", {}).get("dy", 0.0) if w["id"].startswith("w_pass") else 0.0),
                                     _f(w["x2"]), _f(w["y2"]) + (ADJUST.get("passer", {}).get("dy", 0.0) if w["id"].startswith("w_pass") else 0.0))
                if d < 90.0 and 0.0 < t < 1.0:
                    hit = w
                    break
            if hit is None:
                out.append(p)
                continue
            z0 = r.z0
            if hit["kind"] == "baie":
                sill, top = 40.0, (r.height - 30.0)
            else:
                sill, top = 110.0, 210.0
            gz0, gz1 = max(p["z0"], z0 + sill), min(p["z1"], z0 + top)
            if gz1 - gz0 < 30.0:
                out.append(p)
                continue
            if gz0 > p["z0"] + 1.0:
                out.append(dict(p, z1=gz0))
            out.append(dict(p, z0=gz0, z1=gz1, kind="glass"))
            if p["z1"] > gz1 + 1.0:
                out.append(dict(p, z0=gz1))
        return out

    # ------------------------------------------------------------------
    def stairs_plan(self):
        R = self.by_id
        e = R["esc"]
        x0, y0, x1, y1 = e.bbox
        land = 220.0
        half = 200.0
        mid = (x0 + x1) * 0.5
        wf = (x1 - x0) * 0.5 - 20.0 - INSET
        for i, dk in enumerate(DECK_ORDER[:-1]):
            z = DECK_Z[dk]
            # west flight: north from the landing; east flight: south back to the next landing
            self.stairs.append({"x": x0 + INSET + wf / 2, "y0": y1 - land, "y1": y0 + half, "z0": z, "z1": z + 250.0, "w": wf, "room": "esc", "deck": dk})
            self.stairs.append({"x": x1 - INSET - wf / 2, "y0": y0 + half, "y1": y1 - land, "z0": z + 250.0, "z1": z + 500.0, "w": wf, "room": "esc", "deck": dk})
        # floors inside the stairwell: landings and half landings
        e.stair_floors = []
        for i, dk in enumerate(DECK_ORDER):
            z = DECK_Z[dk]
            if i == 0:
                e.stair_floors.append((z, [geom.rect_pts(x0, y0, x1, y1)]))
            elif i == len(DECK_ORDER) - 1:
                e.stair_floors.append((z, [geom.rect_pts(x0, y1 - land, x1, y1), geom.rect_pts(x0, y0, mid, y1 - land)]))
            else:
                e.stair_floors.append((z, [geom.rect_pts(x0, y1 - land, x1, y1)]))
            if i < len(DECK_ORDER) - 1:
                e.stair_floors.append((z + 250.0, [geom.rect_pts(x0, y0, x1, y0 + half)]))
        e.divider = (mid, y0 + half, y1 - land)
        # esc_q: one straight flight from the station (south end) up to the service airlock (north end)
        q = R["esc_q"]
        x0, y0, x1, y1 = q.bbox
        ql = 130.0
        self.stairs.append({"x": (x0 + x1) * 0.5, "y0": y1 - ql, "y1": y0 + ql, "z0": DECK_Z["pg"], "z1": DECK_Z["p0"], "w": (x1 - x0) - 2 * INSET, "room": "esc_q", "deck": "pg"})
        q.stair_floors = [(DECK_Z["pg"], [geom.rect_pts(x0, y0, x1, y1)]), (DECK_Z["p0"], [geom.rect_pts(x0, y0, x1, y0 + ql)])]
        # esc_sal: from the lounge floor up to the mezzanine's south edge
        s = R["esc_sal"]
        x0, y0, x1, y1 = s.bbox
        self.stairs.append({"x": (x0 + x1) * 0.5, "y0": y1, "y1": y0, "z0": DECK_Z["p1"], "z1": DECK_Z["p2"], "w": (x1 - x0), "room": "esc_sal", "deck": "p1"})
        s.no_walls = True
        s.no_ceiling = True
        s.stair_floors = []
        for rid in ("asc_a", "asc_b"):
            a = R[rid]
            a.stair_floors = [(DECK_Z["pg"] - 20.0, [geom.rect_pts(*a.bbox)])]

    # ------------------------------------------------------------------
    def qr1_link(self):
        """Opening from the glass tube (passer) onto the QuarterRoom1 west door tube, which starts at x = -19.3 m."""
        p = self.by_id["passer"]
        v = self.add_volume("qr1_link", geom.rect_pts(-2400.0, -230.0, -1930.0, 230.0), "p1", 0.0, 360.0, p, kind="connector")
        v.links = ("passer", "QR1")
        v.open_ends = True
        self.notes.append("raccord passer -> QuarterRoom1 : volume x -24..-19.3 m, porte ronde AShipDoor dans la copie")

    def compute(self):
        self.stairs_plan()
        self.links()
        self.qr1_link()
        self.open_edges_list()
        for r in self.rooms + self.extras:
            r.kind_floor = (lambda rr=r: not getattr(rr, "stair_floors", None) and not rr.type in SHAFT_TYPES)
        pieces = []
        for r in self.built():
            pieces += self.wall_pieces(r)
        pieces = self.apply_frames(pieces)
        pieces = self.apply_glass(pieces)
        self.walls = self._drop_slivers(pieces)
        # floors and ceilings
        for i, r in enumerate(self.built()):
            off = (r.idx % 7) * 0.15
            sf = getattr(r, "stair_floors", None)
            if sf is not None:
                for (z, polys) in sf:
                    self.floors.append({"room": r.id, "z": z + off, "polys": polys, "kind": "floor"})
            elif r.id != "esc_sal":
                self.floors.append({"room": r.id, "z": r.z0 + off, "polys": r.polys, "kind": "floor"})
            if not r.no_ceiling and r.id not in ("esc_sal",):
                self.floors.append({"room": r.id, "z": r.z1 - off, "polys": r.polys, "kind": "glass_ceiling" if r.glass_ceiling else "ceiling"})
        # doors on frames
        for f in self.frames:
            nx, ny = f["n"]
            self.doors.append({"p": f["p"], "n": f["n"], "z": f["z"], "locked": f["locked"], "label": f["label"], "room": f["zone_room"]})
        return self

    def _drop_slivers(self, pieces):
        """Bisection leaves wall stubs a few cm long at the edge of openings: drop those inside a passage volume."""
        vols = [v for v in self.extras if getattr(v, "links", None)]
        out = []
        for p in pieces:
            L = math.hypot(p["b"][0] - p["a"][0], p["b"][1] - p["a"][1])
            if p["kind"] in ("wall", "railing", "glass") and L < 45.0:
                mx, my = (p["a"][0] + p["b"][0]) * 0.5, (p["a"][1] + p["b"][1]) * 0.5
                if any(v.id != p["room"] and p["z0"] >= v.z0 - 1.0 and p["z1"] <= v.z1 + 1.0 and v.depth(mx, my) > 10.0 for v in vols):
                    continue
            out.append(p)
        return out

    # ------------------------------------------------------------------
    def graph(self):
        """Walkable adjacency between built rooms (doors that open, gaps, connectors, stairs)."""
        g = {}

        def add(a, b):
            g.setdefault(a, set()).add(b)
            g.setdefault(b, set()).add(a)
        for v in self.extras:
            lk = getattr(v, "links", None)
            if lk:
                add(v.id, lk[0])
                add(v.id, lk[1])
        for f in self.frames:
            if not f["locked"] and f["rooms"][1]:
                add(*f["rooms"])
        for (a, b, _z0, _z1) in self.open_edges:
            add(a, b)
        for (a, b) in self.merged:
            add(a, b)
        add("esc_sal", "salon")
        add("esc_sal", "mezz")
        return g

    def path(self, start, goal):
        g = self.graph()
        prev = {start: None}
        todo = [start]
        while todo:
            n = todo.pop(0)
            if n == goal:
                out = []
                while n:
                    out.append(n)
                    n = prev[n]
                return list(reversed(out))
            for m in sorted(g.get(n, ())):
                if m not in prev:
                    prev[m] = n
                    todo.append(m)
        return None

    def reachable(self, start):
        g = self.graph()
        seen = {start}
        todo = [start]
        while todo:
            n = todo.pop()
            for m in g.get(n, ()):
                if m not in seen:
                    seen.add(m)
                    todo.append(m)
        return seen

    def report(self):
        built = self.built()
        lines = ["salles construites : %d (dont %d volumes de passage / connecteurs)" % (len(built), len([r for r in built if r in self.extras]))]
        lines.append("pièces de mur : %d, rambardes : %d, vitrages : %d, cadres : %d" % (
            len([w for w in self.walls if w["kind"] == "wall"]), len([w for w in self.walls if w["kind"] == "railing"]),
            len([w for w in self.walls if w["kind"] == "glass"]), len([w for w in self.walls if w["kind"] == "frame"])))
        lines.append("portes : %d (verrouillées %d), volées d'escalier : %d" % (len(self.doors), len([d for d in self.doors if d["locked"]]), len(self.stairs)))
        lines += ["note : " + n for n in self.notes]
        lines += ["PROBLÈME : " + p for p in self.problems]
        return "\n".join(lines)


def _subtract(intervals, lo, hi):
    out = []
    for (a, b) in intervals:
        if hi <= a or lo >= b:
            out.append((a, b))
            continue
        if lo > a:
            out.append((a, lo))
        if hi < b:
            out.append((hi, b))
    return out


def load_plan(path=None):
    if path is None:
        here = os.path.dirname(os.path.abspath(__file__))
        path = os.path.normpath(os.path.join(here, "..", "..", "..", "Docs", "Quarters", "plan-v3-etape0.json"))
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def build_layout(path=None):
    return Layout(load_plan(path)).compute()
