"""Builds one room from a spec (specs/<id>.json) and a kit (kits/<kit>.json).

Room space: x from 0 to size_x, y from 0 to size_y, floor at z = 0 (cm). Walls are placed outside
that box, so the inside dimensions are exact. Walls: south (y = 0), north (y = size_y),
west (x = 0), east (x = size_x). A door "offset_m" is measured along its wall from the
south-west end (west/east walls: from y = 0; south/north walls: from x = 0).

Everything spawned is tagged "RB_<id>" and filed under World Outliner folder RoomBuilder/<id>,
so a rebuild deletes the previous version first. Deterministic for a given seed.
"""
import math
import os
import random

import unreal

from . import common

M = 100.0  # cm per metre

# Lighting recipes. Intensities in candelas for the project's FIXED exposure (auto exposure off).
# First test (substation_b, no PostProcessVolume): 3500 cd per light burned to white, so values
# are ~10x lower. A spec can scale every light with "light_scale" (e.g. 0.5 or 2.0).
LIGHTING = {
    "industrial_dim": {
        "grid_m": 8.0, "intensity": 350.0, "temperature": 4300.0, "radius_m": 14.0, "shadows_every": 2,
        "accents": {"count": 4, "intensity": 90.0, "color": [1.0, 0.35, 0.08], "radius_m": 6.0, "height_m": 1.2},
    },
    "crew_neutral": {
        "grid_m": 6.0, "intensity": 400.0, "temperature": 5200.0, "radius_m": 12.0, "shadows_every": 3,
        "accents": {"count": 0},
    },
    "luxury_warm": {
        "grid_m": 5.0, "intensity": 250.0, "temperature": 3000.0, "radius_m": 10.0, "shadows_every": 2,
        "accents": {"count": 6, "intensity": 60.0, "color": [1.0, 0.7, 0.4], "radius_m": 5.0, "height_m": 1.8},
    },
    "emergency": {
        "grid_m": 10.0, "intensity": 90.0, "temperature": 6500.0, "radius_m": 10.0, "shadows_every": 1,
        "accents": {"count": 4, "intensity": 150.0, "color": [1.0, 0.05, 0.02], "radius_m": 9.0, "height_m": 2.5},
    },
}

WALLS = ("south", "north", "west", "east")


class RoomBuilder(object):
    def __init__(self, spec, kit):
        self.spec = spec
        self.kit = kit
        self.id = spec["id"]
        self.tag = "RB_" + self.id
        self.sx = float(spec["size_m"][0]) * M
        self.sy = float(spec["size_m"][1]) * M
        self.h = float(spec.get("height_m", 4.0)) * M
        self.rng = random.Random(spec.get("seed", 1))
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.report = {"id": self.id, "spawned": {}, "missing": [], "notes": [], "measured": {}}
        self.occupied = []  # 2D boxes (minx, miny, maxx, maxy) taken by props
        self.origin = unreal.Vector(*[float(v) * M for v in spec.get("origin_m", [0, 0, 0])])

    # ------------------------------------------------------------------
    # Utilities
    # ------------------------------------------------------------------

    def kit_mesh(self, key):
        """A mesh for a kit role; a list picks one at random (seeded)."""
        value = self.kit.get(key)
        if isinstance(value, list):
            value = self.rng.choice(value) if value else None
        info = common.mesh(value) if value else None
        if value and not info and value not in self.report["missing"]:
            self.report["missing"].append(value)
        if info and value not in self.report["measured"]:
            self.report["measured"][value] = [round(info.size.x), round(info.size.y), round(info.size.z)]
        return info

    def set_mesh(self, name):
        """A mesh from a prop set of the kit."""
        options = self.kit.get("props", {}).get(name, [])
        if not options:
            self.report["notes"].append("Empty prop set: %s" % name)
            return None
        path = self.rng.choice(options)
        info = common.mesh(path)
        if not info:
            if path not in self.report["missing"]:
                self.report["missing"].append(path)
            return None
        if path not in self.report["measured"]:
            self.report["measured"][path] = [round(info.size.x), round(info.size.y), round(info.size.z)]
        return info

    def spawn_mesh(self, info, location, yaw, group, label, flip=False):
        loc = unreal.Vector(location.x + self.origin.x, location.y + self.origin.y, location.z + self.origin.z)
        actor = self.actors.spawn_actor_from_object(info.mesh, loc, common.rotator(yaw, flip))
        if not actor:
            self.report["notes"].append("Spawn failed: %s" % info.path)
            return None
        self._finish(actor, group, label)
        return actor

    def _finish(self, actor, group, label):
        tags = list(actor.tags)
        tags += [unreal.Name("RoomBuilder"), unreal.Name(self.tag)]
        zone = self.spec.get("zone_tag")
        if zone:
            tags.append(unreal.Name(zone))
        actor.tags = tags
        actor.set_folder_path(unreal.Name("RoomBuilder/%s/%s" % (self.id, group)))
        count = self.report["spawned"].get(group, 0) + 1
        self.report["spawned"][group] = count
        actor.set_actor_label("%s_%s_%02d" % (self.id, label, count))

    # ------------------------------------------------------------------
    # Build
    # ------------------------------------------------------------------

    def clear(self):
        removed = 0
        for actor in self.actors.get_all_level_actors():
            if unreal.Name(self.tag) in actor.tags:
                self.actors.destroy_actor(actor)
                removed += 1
        if removed:
            common.log("Removed %d actors of the previous %s" % (removed, self.id))

    def build(self):
        self.clear()
        self.build_floor_and_ceiling()
        for wall in WALLS:
            self.build_wall(wall)
        self.build_pillars()
        self.build_lights()
        self.build_dressing()
        self.build_cameras()
        return self.report

    # --- Shell -----------------------------------------------------------

    def build_floor_and_ceiling(self):
        floor = self.kit_mesh("floor")
        if floor:
            self.tile_plane(floor, 0.0, flip=False, group="Shell", label="Floor", top_at=0.0)
        if self.spec.get("ceiling", True):
            ceiling = self.kit_mesh("ceiling") or floor
            if ceiling:
                self.tile_plane(ceiling, self.h, flip=bool(self.kit.get("ceiling_flip", True)), group="Shell", label="Ceiling", bottom_at=self.h)

    def tile_plane(self, info, z, flip, group, label, top_at=None, bottom_at=None):
        fx, fy, fz = common.footprint(info, 0, flip)
        if fx < 10 or fy < 10:
            self.report["notes"].append("Plane mesh too small: %s" % info.path)
            return
        nx = int(math.ceil(self.sx / fx - 0.01))
        ny = int(math.ceil(self.sy / fy - 0.01))
        zmin = (top_at - fz) if top_at is not None else bottom_at
        for i in range(nx):
            for j in range(ny):
                loc = common.location_for_min_corner(info, 0, (i * fx, j * fy, zmin), flip)
                self.spawn_mesh(info, loc, 0, group, label, flip)

    def wall_frame(self, wall):
        """(start point, direction, length, inward normal) of a wall, in room space."""
        if wall == "south":
            return (0.0, 0.0), (1.0, 0.0), self.sx, (0.0, 1.0)
        if wall == "north":
            return (0.0, self.sy), (1.0, 0.0), self.sx, (0.0, -1.0)
        if wall == "west":
            return (0.0, 0.0), (0.0, 1.0), self.sy, (1.0, 0.0)
        return (self.sx, 0.0), (0.0, 1.0), self.sy, (-1.0, 0.0)

    def wall_yaw(self, info, wall):
        """Yaw that lays the mesh length along the wall, its face toward the room."""
        along_x = wall in ("south", "north")
        base = 0.0 if (info.length_axis == "x") == along_x else 90.0
        if wall in ("north", "east"):
            base += 180.0
        if self.kit.get("wall_flip", False):
            base += 180.0
        return base % 360.0

    def doors_on(self, wall):
        spans = []
        for door in self.spec.get("doors", []):
            if door.get("wall") == wall:
                center = float(door["offset_m"]) * M
                half = float(door.get("width_m", 4.0)) * M * 0.5
                spans.append((center - half, center + half, door))
        return spans

    def build_wall(self, wall):
        if wall in self.spec.get("open_walls", []):
            return
        info = self.kit_mesh("wall")
        if not info:
            return
        (ox, oy), (dx, dy), length, (nx, ny) = self.wall_frame(wall)
        yaw = self.wall_yaw(info, wall)
        seg = info.length
        rows = max(1, int(math.ceil(self.h / max(info.size.z, 1.0) - 0.01)))
        doors = self.doors_on(wall)
        count = int(math.ceil(length / seg - 0.01))

        for k in range(count):
            a = k * seg
            b = min(a + seg, length)
            blocked = [d for d in doors if a < d[1] - 1 and b > d[0] + 1]
            for row in range(rows):
                z = row * info.size.z
                # Over a door, keep the rows that reach above the door piece (hidden behind it).
                if blocked and z + info.size.z <= float(blocked[0][2].get("height_m", 3.0)) * M + 1:
                    continue
                self.place_along_wall(info, wall, yaw, a, z, group="Shell", label="Wall_" + wall)
        for (s, e, door) in doors:
            self.build_door(wall, (s + e) * 0.5, door)

    def place_along_wall(self, info, wall, yaw, along, z, group, label, inset=0.0):
        """Places a mesh whose rotated bounds start at 'along' on the wall line, outside the room
        (inset = 0) or inside it against the wall (inset > 0 = gap from the wall)."""
        fx, fy, fz = common.footprint(info, yaw)
        (ox, oy), (dx, dy), _, (nx, ny) = self.wall_frame(wall)
        depth = fy if dx != 0 else fx
        px = ox + dx * along
        py = oy + dy * along
        if inset > 0:
            # Inside: from the wall line toward the room.
            near = inset
            far = inset + depth
        else:
            near = -depth
            far = 0.0
        if dx != 0:  # wall along x
            ymin = py + (near if ny > 0 else -far)
            target = (px, ymin, z)
        else:
            xmin = px + (near if nx > 0 else -far)
            target = (xmin, py, z)
        loc = common.location_for_min_corner(info, yaw, target)
        return self.spawn_mesh(info, loc, yaw, group, label), target, (fx, fy)

    def build_door(self, wall, center, door):
        info = self.kit_mesh(door.get("kit_key", "door"))
        if not info:
            return
        yaw = self.wall_yaw(info, wall)
        (ox, oy), (dx, dy), _, (nx, ny) = self.wall_frame(wall)
        # Centred on the wall line.
        cx = ox + dx * center
        cy = oy + dy * center
        loc = common.location_for_center(info, yaw, (cx, cy), 0.0)
        self.spawn_mesh(info, loc, yaw, "Doors", "Door_" + wall)

    def build_pillars(self):
        info = self.kit_mesh("pillar")
        if not info:
            return
        points = [(0.0, 0.0), (self.sx, 0.0), (0.0, self.sy), (self.sx, self.sy)]
        every = float(self.spec.get("pillar_every_m", 0)) * M
        if every > 0:
            for wall in ("south", "north"):
                y = 0.0 if wall == "south" else self.sy
                x = every
                while x < self.sx - 1:
                    points.append((x, y))
                    x += every
        rows = max(1, int(math.ceil(self.h / max(info.size.z, 1.0) - 0.01)))
        for (x, y) in points:
            for row in range(rows):
                loc = common.location_for_center(info, 0, (x, y), row * info.size.z)
                self.spawn_mesh(info, loc, 0, "Shell", "Pillar")

    # --- Lights ----------------------------------------------------------

    def light_recipe(self):
        recipe = dict(LIGHTING.get(self.spec.get("lighting", "industrial_dim"), LIGHTING["industrial_dim"]))
        recipe.update(self.spec.get("lighting_override", {}))
        scale = float(self.spec.get("light_scale", 1.0))
        recipe["intensity"] = float(recipe["intensity"]) * scale
        if recipe.get("accents", {}).get("count"):
            recipe["accents"] = dict(recipe["accents"])
            recipe["accents"]["intensity"] = float(recipe["accents"]["intensity"]) * scale
        return recipe

    def spawn_point_light(self, pos, intensity, radius, temperature=None, color=None, shadows=True, label="Light"):
        loc = unreal.Vector(pos[0] + self.origin.x, pos[1] + self.origin.y, pos[2] + self.origin.z)
        actor = self.actors.spawn_actor_from_class(unreal.PointLight, loc, unreal.Rotator(0, 0, 0))
        if not actor:
            return None
        comp = actor.get_component_by_class(unreal.PointLightComponent)
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        comp.set_intensity(intensity)
        comp.set_attenuation_radius(radius)
        comp.set_cast_shadows(shadows)
        if temperature:
            comp.set_use_temperature(True)
            comp.set_temperature(temperature)
        if color:
            comp.set_light_color(unreal.LinearColor(color[0], color[1], color[2], 1.0))
        self._finish(actor, "Lights", label)
        return actor

    def build_lights(self):
        r = self.light_recipe()
        step = float(r["grid_m"]) * M
        nx = max(1, int(round(self.sx / step)))
        ny = max(1, int(round(self.sy / step)))
        z = self.h - 60.0
        index = 0
        for i in range(nx):
            for j in range(ny):
                x = (i + 0.5) * self.sx / nx
                y = (j + 0.5) * self.sy / ny
                shadows = (index % max(1, int(r.get("shadows_every", 2)))) == 0
                self.spawn_point_light((x, y, z), r["intensity"], r["radius_m"] * M, r.get("temperature"), None, shadows, "Main")
                index += 1
        acc = r.get("accents", {})
        for k in range(int(acc.get("count", 0))):
            wall = WALLS[k % 4]
            (ox, oy), (dx, dy), length, (wx, wy) = self.wall_frame(wall)
            along = (0.25 + 0.5 * self.rng.random()) * length
            pos = (ox + dx * along + wx * 60.0, oy + dy * along + wy * 60.0, float(acc.get("height_m", 1.5)) * M)
            self.spawn_point_light(pos, acc["intensity"], acc["radius_m"] * M, None, acc.get("color"), False, "Accent")

    # --- Dressing ---------------------------------------------------------

    def door_keepouts(self, margin_m=1.5):
        """2D boxes in front of each door that props must leave free."""
        boxes = []
        depth = float(self.spec.get("door_clearance_m", 3.0)) * M
        for wall in WALLS:
            (ox, oy), (dx, dy), _, (nx, ny) = self.wall_frame(wall)
            for (s, e, _) in self.doors_on(wall):
                s -= margin_m * M
                e += margin_m * M
                if dx != 0:
                    y0 = oy if ny > 0 else oy - depth
                    boxes.append((ox + s, y0, ox + e, y0 + depth))
                else:
                    x0 = ox if nx > 0 else ox - depth
                    boxes.append((x0, oy + s, x0 + depth, oy + e))
        return boxes

    def walkway_keepouts(self):
        """A straight corridor of clear floor between the doors (and to the room centre)."""
        width = float(self.spec.get("walkway_m", 2.0)) * M
        points = []
        for wall in WALLS:
            (ox, oy), (dx, dy), _, _ = self.wall_frame(wall)
            for (s, e, _) in self.doors_on(wall):
                c = (s + e) * 0.5
                points.append((ox + dx * c, oy + dy * c))
        boxes = []
        center = (self.sx * 0.5, self.sy * 0.5)
        for p in points:
            # L-shaped path: along x then along y, through the centre.
            boxes.append((min(p[0], center[0]) - width / 2, p[1] - width / 2, max(p[0], center[0]) + width / 2, p[1] + width / 2))
            boxes.append((center[0] - width / 2, min(p[1], center[1]) - width / 2, center[0] + width / 2, max(p[1], center[1]) + width / 2))
        return boxes

    @staticmethod
    def overlaps(a, boxes):
        return any(a[0] < b[2] and a[2] > b[0] and a[1] < b[3] and a[3] > b[1] for b in boxes)

    def build_dressing(self):
        dressing = self.spec.get("dressing", {})
        keepout = self.door_keepouts() + self.walkway_keepouts()
        for rule in dressing.get("explicit", []):
            self.place_explicit(rule)
        for rule in dressing.get("along_walls", []):
            self.place_along_walls(rule, keepout)
        for rule in dressing.get("ceiling_runs", []):
            self.place_ceiling_run(rule)
        for rule in dressing.get("clusters", []):
            self.place_cluster(rule, keepout)

    def place_explicit(self, rule):
        info = common.mesh(rule["mesh"]) if "mesh" in rule else self.set_mesh(rule["set"])
        if not info:
            if "mesh" in rule:
                self.report["missing"].append(rule["mesh"])
            return
        yaw = float(rule.get("yaw", 0))
        x, y = float(rule["at_m"][0]) * M, float(rule["at_m"][1]) * M
        loc = common.location_for_center(info, yaw, (x, y), float(rule.get("z_m", 0)) * M)
        self.spawn_mesh(info, loc, yaw, "Props", rule.get("label", "Explicit"))
        fx, fy, _ = common.footprint(info, yaw)
        self.occupied.append((x - fx / 2, y - fy / 2, x + fx / 2, y + fy / 2))

    def place_along_walls(self, rule, keepout):
        every = float(rule.get("every_m", 3.0)) * M
        chance = float(rule.get("chance", 0.7))
        gap = float(rule.get("gap_m", 0.1)) * M
        flip = bool(self.kit.get("props_face_flip", False))
        for wall in rule.get("walls", list(WALLS)):
            (ox, oy), (dx, dy), length, _ = self.wall_frame(wall)
            along = every * 0.5
            while along < length - every * 0.25:
                if self.rng.random() <= chance:
                    info = self.set_mesh(rule["set"])
                    if info:
                        yaw = self.wall_yaw(info, wall) + (180.0 if flip else 0.0)
                        fx, fy, _ = common.footprint(info, yaw)
                        start = along - (fx if dx != 0 else fy) * 0.5
                        # Predict the 2D box before spawning.
                        depth = fy if dx != 0 else fx
                        if dx != 0:
                            y0 = gap if oy == 0 else self.sy - gap - depth
                            box = (start, y0, start + fx, y0 + depth)
                        else:
                            x0 = gap if ox == 0 else self.sx - gap - depth
                            box = (x0, start, x0 + depth, start + fy)
                        if not self.overlaps(box, keepout + self.occupied):
                            self.place_along_wall(info, wall, yaw, start, float(rule.get("z_m", 0)) * M, "Props", rule["set"], inset=gap)
                            self.occupied.append(box)
                along += every

    def place_ceiling_run(self, rule):
        axis = rule.get("axis", "x")
        count = int(rule.get("count", 1))
        drop = float(rule.get("drop_m", 0.2)) * M
        for n in range(count):
            info = self.set_mesh(rule["set"])
            if not info:
                continue
            yaw = 0.0 if (info.length_axis == axis) else 90.0
            fx, fy, fz = common.footprint(info, yaw)
            span = self.sx if axis == "x" else self.sy
            cross = self.sy if axis == "x" else self.sx
            offset = cross * (n + 1) / (count + 1)
            seg = fx if axis == "x" else fy
            pieces = int(math.ceil(span / max(seg, 1.0) - 0.01))
            z = self.h - drop - fz
            for k in range(pieces):
                if axis == "x":
                    target = (k * seg, offset - fy / 2, z)
                else:
                    target = (offset - fx / 2, k * seg, z)
                loc = common.location_for_min_corner(info, yaw, target)
                self.spawn_mesh(info, loc, yaw, "Props", rule["set"])

    def place_cluster(self, rule, keepout):
        count = int(rule.get("count", 4))
        margin = float(rule.get("wall_margin_m", 1.0)) * M
        placed = 0
        tries = 0
        while placed < count and tries < count * 25:
            tries += 1
            info = self.set_mesh(rule["set"])
            if not info:
                return
            yaw = self.rng.choice([0.0, 90.0, 180.0, 270.0])
            fx, fy, _ = common.footprint(info, yaw)
            if self.sx - 2 * margin <= fx or self.sy - 2 * margin <= fy:
                continue
            x = self.rng.uniform(margin + fx / 2, self.sx - margin - fx / 2)
            y = self.rng.uniform(margin + fy / 2, self.sy - margin - fy / 2)
            box = (x - fx / 2, y - fy / 2, x + fx / 2, y + fy / 2)
            if self.overlaps(box, keepout + self.occupied):
                continue
            loc = common.location_for_center(info, yaw, (x, y), 0.0)
            self.spawn_mesh(info, loc, yaw, "Props", rule["set"])
            self.occupied.append(box)
            placed += 1
        if placed < count:
            self.report["notes"].append("Cluster %s: %d/%d placed (room too full)" % (rule["set"], placed, count))

    # --- Review cameras ---------------------------------------------------

    def build_cameras(self):
        """Eye-level cameras in the four corners looking across, and one high view, for captures."""
        eye = 165.0
        inset = 120.0
        corners = [(inset, inset), (self.sx - inset, inset), (self.sx - inset, self.sy - inset), (inset, self.sy - inset)]
        center = (self.sx * 0.5, self.sy * 0.5)
        views = []
        for (x, y) in corners:
            yaw = math.degrees(math.atan2(center[1] - y, center[0] - x))
            views.append(((x, y, eye), unreal.Rotator(0.0, -8.0, yaw)))
        views.append(((center[0] - self.sx * 0.45, center[1], self.h - 40.0), unreal.Rotator(0.0, -35.0, 0.0)))
        for (pos, rot) in views:
            loc = unreal.Vector(pos[0] + self.origin.x, pos[1] + self.origin.y, pos[2] + self.origin.z)
            cam = self.actors.spawn_actor_from_class(unreal.CameraActor, loc, rot)
            if cam:
                cam.camera_component.set_editor_property("field_of_view", 90.0)
                self._finish(cam, "Cameras", "Cam")
        self.report["cameras"] = len(views)


def find_spec(name):
    path = name if name.endswith(".json") else os.path.join(common.SPECS_DIR, name + ".json")
    if not os.path.isfile(path):
        raise RuntimeError("Spec not found: %s" % path)
    return common.load_json(path)


def open_level(path):
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        level.load_level(path)
    else:
        try:
            level.new_level(path, False)  # not World Partition: a room is a small level
        except TypeError:
            level.new_level(path)
    return level


def run(spec_name, here=False):
    spec = find_spec(spec_name)
    kit = common.load_json(os.path.join(common.KITS_DIR, spec["kit"] + ".json"))
    level = None
    if not here and spec.get("level"):
        level = open_level(spec["level"])
    builder = RoomBuilder(spec, kit)
    report = builder.build()
    if level:
        level.save_current_level()
    out = os.path.join(common.saved_dir(), "build_%s.json" % spec["id"])
    common.save_json(out, report)
    common.log("Built %s: %s. Missing meshes: %d. Report: %s" % (
        spec["id"], report["spawned"], len(report["missing"]), out))
    return report
