"""Shared helpers: paths, logging, JSON, mesh measuring and aligned placement."""
import json
import math
import os

import unreal

ROOT = os.path.dirname(os.path.abspath(__file__))
SPECS_DIR = os.path.join(ROOT, "specs")
KITS_DIR = os.path.join(ROOT, "kits")


def saved_dir():
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "RoomBuilder")
    os.makedirs(path, exist_ok=True)
    return path


def log(msg):
    unreal.log("[RoomBuilder] " + str(msg))


def warn(msg):
    unreal.log_warning("[RoomBuilder] " + str(msg))


def load_json(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def save_json(path, data):
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)


# ---------------------------------------------------------------------------
# Meshes
# ---------------------------------------------------------------------------

_mesh_cache = {}


class MeshInfo(object):
    """A static mesh and its measured local bounds (cm)."""

    def __init__(self, path, mesh):
        self.path = path
        self.mesh = mesh
        box = mesh.get_bounding_box()
        self.min = unreal.Vector(box.min.x, box.min.y, box.min.z)
        self.max = unreal.Vector(box.max.x, box.max.y, box.max.z)
        self.size = unreal.Vector(self.max.x - self.min.x, self.max.y - self.min.y, self.max.z - self.min.z)

    @property
    def length_axis(self):
        """'x' or 'y': the longest horizontal axis (wall length, pipe length...)."""
        return "x" if self.size.x >= self.size.y else "y"

    @property
    def length(self):
        return max(self.size.x, self.size.y)

    @property
    def depth(self):
        return min(self.size.x, self.size.y)


def mesh(path):
    """Loads a static mesh by path (/Game/...). Returns MeshInfo or None (logged once)."""
    if not path:
        return None
    if path in _mesh_cache:
        return _mesh_cache[path]
    asset = unreal.EditorAssetLibrary.load_asset(path)
    info = None
    if isinstance(asset, unreal.StaticMesh):
        info = MeshInfo(path, asset)
    else:
        warn("Mesh not found or not a StaticMesh: %s" % path)
    _mesh_cache[path] = info
    return info


def rotated_bounds(info, yaw, flip=False):
    """Min/max of the mesh bounds after an optional upside-down flip (roll 180) and a yaw (multiple of 90)."""
    rad = math.radians(yaw)
    c, s = round(math.cos(rad)), round(math.sin(rad))
    pts = []
    for x in (info.min.x, info.max.x):
        for y in (info.min.y, info.max.y):
            for z in (info.min.z, info.max.z):
                if flip:  # roll 180 around X: y -> -y, z -> -z
                    y2, z2 = -y, -z
                else:
                    y2, z2 = y, z
                pts.append((x * c - y2 * s, x * s + y2 * c, z2))
    mins = tuple(min(p[i] for p in pts) for i in range(3))
    maxs = tuple(max(p[i] for p in pts) for i in range(3))
    return mins, maxs


def location_for_min_corner(info, yaw, target_min, flip=False):
    """Location to give the actor so its rotated bounds start at target_min (x, y, z)."""
    rmin, _ = rotated_bounds(info, yaw, flip)
    return unreal.Vector(target_min[0] - rmin[0], target_min[1] - rmin[1], target_min[2] - rmin[2])


def location_for_center(info, yaw, center_xy, bottom_z, flip=False):
    """Location so the rotated bounds are centred on center_xy with their bottom at bottom_z."""
    rmin, rmax = rotated_bounds(info, yaw, flip)
    cx = (rmin[0] + rmax[0]) * 0.5
    cy = (rmin[1] + rmax[1]) * 0.5
    return unreal.Vector(center_xy[0] - cx, center_xy[1] - cy, bottom_z - rmin[2])


def rotator(yaw, flip=False):
    """unreal.Rotator from a yaw and an optional upside-down flip."""
    return unreal.Rotator(roll=180.0 if flip else 0.0, pitch=0.0, yaw=float(yaw))


def footprint(info, yaw, flip=False):
    """(size_x, size_y, size_z) of the rotated bounds."""
    rmin, rmax = rotated_bounds(info, yaw, flip)
    return (rmax[0] - rmin[0], rmax[1] - rmin[1], rmax[2] - rmin[2])
