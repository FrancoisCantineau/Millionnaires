"""Kit survey: measures every static mesh of the given content folders and guesses its role.

Output: Saved/RoomBuilder/kit_survey.json, used to write the curated kits (kits/*.json).
"""
import os

import unreal

from . import common

DEFAULT_FOLDERS = ["/Game"]
SKIP_FOLDERS = ("/Game/Developers", "/Game/__ExternalActors__", "/Game/__ExternalObjects__")

# Order matters: first match wins.
ROLE_KEYWORDS = [
    ("door", ["door", "gate", "hatch"]),
    ("window", ["window", "glass"]),
    ("stairs", ["stair", "step"]),
    ("railing", ["railing", "rail", "fence", "balust"]),
    ("pillar", ["pillar", "column", "beam", "support"]),
    ("ceiling", ["ceiling", "ceilling", "roof"]),
    ("floor", ["floor", "ground", "tile", "plate"]),
    ("wall", ["wall", "panel"]),
    ("trim", ["trim", "edge", "corner", "border"]),
    ("light", ["light", "lamp", "neon", "fluo"]),
    ("pipe", ["pipe", "cable", "wire", "duct", "vent", "tube"]),
    ("furniture", ["chair", "table", "desk", "bed", "sofa", "couch", "bench", "seat", "shelf", "locker", "cabinet"]),
    ("container", ["crate", "box", "barrel", "bag", "case", "container"]),
    ("machine", ["machine", "conditioner", "generator", "console", "screen", "terminal", "valve", "device", "camera"]),
]


def guess_role(name):
    low = name.lower()
    for role, keys in ROLE_KEYWORDS:
        if any(k in low for k in keys):
            return role
    return "prop"


def grid_fit(value, steps=(400.0, 200.0, 100.0)):
    """The largest grid step this size is a clean multiple of (5% tolerance), else 0."""
    if value < 50.0:
        return 0
    for step in steps:
        ratio = value / step
        if abs(ratio - round(ratio)) < 0.05 and round(ratio) >= 1:
            return int(step)
    return 0


def run(folders=None):
    folders = folders or DEFAULT_FOLDERS
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    entries = []
    for folder in folders:
        for data in registry.get_assets_by_path(folder, recursive=True):
            if str(data.asset_class_path.asset_name) != "StaticMesh":
                continue
            package = str(data.package_name)
            if package.startswith(SKIP_FOLDERS):
                continue
            path = "%s.%s" % (package, data.asset_name)
            asset = data.get_asset()
            if not isinstance(asset, unreal.StaticMesh):
                continue
            info = common.MeshInfo(path, asset)  # not cached: the survey loads thousands of meshes
            name = str(data.asset_name)
            parts = package.split("/")
            entries.append({
                "path": path,
                "name": name,
                "pack": parts[2] if len(parts) > 2 else "",
                "role": guess_role(name),
                "size": [round(info.size.x, 1), round(info.size.y, 1), round(info.size.z, 1)],
                "min": [round(info.min.x, 1), round(info.min.y, 1), round(info.min.z, 1)],
                "length_axis": info.length_axis,
                "grid": grid_fit(info.length),
                "height_grid": grid_fit(info.size.z),
            })
            if len(entries) % 300 == 0:
                common.log("Survey: %d meshes..." % len(entries))
                unreal.SystemLibrary.collect_garbage()

    entries.sort(key=lambda e: (e["pack"], e["role"], e["name"]))
    packs = {}
    for e in entries:
        p = packs.setdefault(e["pack"], {})
        p[e["role"]] = p.get(e["role"], 0) + 1

    out = os.path.join(common.saved_dir(), "kit_survey.json")
    common.save_json(out, {"mesh_count": len(entries), "packs": packs, "meshes": entries})
    common.log("Survey: %d meshes in %d packs -> %s" % (len(entries), len(packs), out))
    return out
