"""Galaxy kit access and low-level placement helpers for the crew quarters builder.

Coordinates are world centimetres: X east, Y north, Z up. Everything spawned is tagged
TAG (and a per-chunk tag) and filed in an Outliner folder, so a rebuild can wipe it.
"""
import math

import unreal

TAG = "QuartersBuilder"
GALAXY = "/Game/Galaxy"

eal = unreal.EditorAssetLibrary

# Darker, metallic variants of the kit's bright panels, used everywhere but in the lived-in rooms.
REMAP = {
    "MI_Smooth_Surface": "MI_Smooth_Surface_Metal",
    "MI_Large_Panel": "MI_Large_Panel_Metal",
}
WARM_ROOMS = ("Cabin", "Lounge", "Hub/Deck1/Props")
# Shell pieces turned into instanced meshes (one component per chunk and mesh).
BATCH_LABELS = {"Wall", "HubWall", "HubWallTop", "CorrWall", "CorrWallTop", "EndWall", "EndWallTop", "CabinWall",
                "CabinWallTop", "StairWall", "StairWallTop", "Shaft", "ShaftTop", "Divider", "RoomWall", "RoomWallTop",
                "LoungeWall", "LoungeWallTop", "AirlockWall", "AirlockWallTop", "Floor", "Ceiling", "Threshold",
                "Landing", "HalfLanding", "Pit", "DoorFrame", "Pipe_Long_A", "Number", "Glass",
                "Attach", "Insert", "Pillar", "PillarCap", "Cable", "PipeRun", "TechPanel", "Valve"}

_paths = None
_assets = {}


def log(msg):
    unreal.log_warning("[quarters] " + str(msg))


def _index():
    global _paths
    if _paths is None:
        _paths = {}
        for p in eal.list_assets(GALAXY, recursive=True, include_folder=False):
            pkg = p.split(".")[0]
            _paths.setdefault(pkg.split("/")[-1], pkg)
    return _paths


def asset(name):
    """Loads a Galaxy asset by its short name (SM_Floor_4x4_A) or a full /Game path."""
    if name in _assets:
        return _assets[name]
    path = name if name.startswith("/") else _index().get(name)
    obj = eal.load_asset(path) if path else None
    if obj is None:
        log("MISSING asset %s" % name)
    _assets[name] = obj
    return obj


_inst_ok = {}
# Pack masters reported by Map Check as missing bUsedWithInstancedStaticMeshes. They are not ours to
# re-save, so meshes using them stay plain static mesh actors (instanced, they would lose their material
# outside the editor).
NO_ISM_MASTERS = {"MAT_Trims_Master", "MM_base_master", "MM_Glass_02a", "MAT_Glass_Master"}


def _instancing_ok(mesh, mats):
    n = len(mesh.static_materials) if hasattr(mesh, "static_materials") else len(mats)
    for i in range(max(n, len(mats))):
        mat = mats[i] if i < len(mats) and mats[i] is not None else (mesh.get_material(i) if i < n else None)
        if mat is None:
            continue
        key = mat.get_path_name()
        if key not in _inst_ok:
            ok = True
            try:
                base = mat.get_base_material()
                ok = not (base and base.get_name() in NO_ISM_MASTERS and not base.get_editor_property("used_with_instanced_static_meshes"))
            except Exception:
                ok = True
            _inst_ok[key] = ok
            if not ok:
                log("not instanced (pack master %s lacks instanced-mesh usage): %s" % (base.get_name(), key))
        if not _inst_ok[key]:
            return False
    return True


def tag(name):
    """FGameplayTag from its name ('' gives an empty tag)."""
    t = unreal.GameplayTag()
    if name:
        if not t.import_text('(TagName="%s")' % name):
            log("Unknown gameplay tag %s" % name)
    return t


def yaw_for_normal(nx, ny):
    """Yaw that turns a kit wall piece (length along +X, finished face toward +Y) so its face points to (nx, ny)."""
    return math.degrees(math.atan2(ny, nx)) - 90.0


class Placer(object):
    """Spawns and files actors. One instance per build."""

    def __init__(self):
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.counts = {}
        self.folder = "Quarters"
        self.chunk = "Misc"
        self.remap = True
        self.batch = True
        self.groups = {}
        self.instances = 0

    # -- bookkeeping ------------------------------------------------------

    def at(self, folder):
        """Sets the Outliner folder (under Quarters/) for what follows; returns self."""
        self.chunk = folder
        self.folder = "Quarters/" + folder
        self.remap = not any(w in folder for w in WARM_ROOMS)
        return self

    def finish(self, actor, label):
        actor.tags = [unreal.Name(TAG), unreal.Name("QB_" + self.chunk.replace("/", "_"))]
        actor.set_folder_path(unreal.Name(self.folder))
        key = self.chunk + "/" + label
        n = self.counts.get(key, 0) + 1
        self.counts[key] = n
        actor.set_actor_label("%s_%s_%02d" % (self.chunk.replace("/", "_"), label, n))
        return actor

    def clear(self):
        removed = 0
        for a in self.actors.get_all_level_actors():
            if unreal.Name(TAG) in a.tags:
                self.actors.destroy_actor(a)
                removed += 1
        return removed

    def total(self):
        return sum(self.counts.values())

    # -- spawning ---------------------------------------------------------

    def spawn(self, cls, loc, yaw=0.0, label="Actor", pitch=0.0, roll=0.0):
        a = self.actors.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
        if a is None:
            log("Spawn failed: %s" % cls)
            return None
        return self.finish(a, label)

    def _materials(self, m, material, remap):
        """Per-slot material overrides (None = keep the mesh's own)."""
        slots = max(1, len(m.static_materials))
        if material is not None:
            mat = asset(material) if isinstance(material, str) else material
            return [mat] * slots
        out = [None] * slots
        table = REMAP
        if isinstance(remap, dict):
            table = dict(REMAP, **remap) if self.remap else remap
        if self.remap if remap is None else remap:
            for i, sm in enumerate(m.static_materials):
                mi = sm.material_interface
                if mi is not None and mi.get_name() in table:
                    out[i] = asset(table[mi.get_name()])
        return out

    def mesh(self, name, loc, yaw=0.0, scale=(1, 1, 1), label=None, pitch=0.0, roll=0.0,
             material=None, collision=True, shadow=True, cull=0.0, hidden=False, remap=None):
        m = asset(name)
        if m is None:
            return None
        label = label or name.replace("SM_", "")
        mats = self._materials(m, material, remap)
        if self.batch and label in BATCH_LABELS and not hidden and _instancing_ok(m, mats):
            # Shell pieces become instances of one component per chunk / mesh / materials.
            key = (self.folder, self.chunk, name, tuple(x.get_path_name() if x else "" for x in mats), collision, shadow, cull)
            xf = unreal.Transform(unreal.Vector(*loc), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), unreal.Vector(*scale))
            self.groups.setdefault(key, (m, mats, []))[2].append(xf)
            self.instances += 1
            return None
        a = self.spawn(unreal.StaticMeshActor, loc, yaw, label, pitch, roll)
        if a is None:
            return None
        c = a.static_mesh_component
        c.set_static_mesh(m)
        a.set_actor_scale3d(unreal.Vector(*scale))
        for i, mat in enumerate(mats):
            if mat is not None:
                c.set_material(i, mat)
        if not collision:
            c.set_collision_profile_name("NoCollision")
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if not shadow:
            c.set_editor_property("cast_shadow", False)
        if cull > 0:
            c.set_editor_property("ld_max_draw_distance", float(cull))
        if hidden:
            c.set_editor_property("visible", False)
            a.set_actor_hidden_in_game(True)
        return a

    def flush(self):
        """Spawns one actor per instance group with a hierarchical instanced static mesh component."""
        sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        made = 0
        for (folder, chunk, name, _mk, collision, shadow, cull), (m, mats, xfs) in self.groups.items():
            self.folder, self.chunk = folder, chunk
            holder = self.spawn(unreal.Actor, (0.0, 0.0, 0.0), 0.0, "Inst_" + name.replace("SM_", ""))
            if holder is None:
                continue
            # The holder's root must be static too, or the static HISM cannot attach to it ("AttachTo ... Aborting").
            holder_root = holder.get_editor_property("root_component")
            if holder_root:
                holder_root.set_mobility(unreal.ComponentMobility.STATIC)
            root = sds.k2_gather_subobject_data_for_instance(holder)[0]
            params = unreal.AddNewSubobjectParams(parent_handle=root, new_class=unreal.HierarchicalInstancedStaticMeshComponent,
                                                  blueprint_context=None)
            handle, fail = sds.add_new_subobject(params)
            if not fail.is_empty():
                log("Instancing failed for %s: %s" % (name, fail))
                continue
            comp = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle))
            comp.set_static_mesh(m)
            comp.set_mobility(unreal.ComponentMobility.STATIC)
            for i, mat in enumerate(mats):
                if mat is not None:
                    comp.set_material(i, mat)
            if not collision:
                comp.set_collision_profile_name("NoCollision")
                comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            if not shadow:
                comp.set_editor_property("cast_shadow", False)
            if cull > 0:
                comp.set_editor_property("instance_end_cull_distance", int(cull))
            comp.add_instances(xfs, False, True)
            made += 1
        self.groups = {}
        return made

    def bp(self, name, loc, yaw=0.0, scale=(1, 1, 1), label=None):
        cls = eal.load_blueprint_class(name if name.startswith("/Game/") else _index().get(name))
        if cls is None:
            log("MISSING blueprint %s" % name)
            return None
        a = self.spawn(cls, loc, yaw, label or name.replace("BP_", ""))
        if a:
            a.set_actor_scale3d(unreal.Vector(*scale))
        return a


def set_rel(comp, loc=None, yaw=None, scale=None):
    if loc is not None:
        comp.set_editor_property("relative_location", unreal.Vector(*loc))
    if yaw is not None:
        comp.set_editor_property("relative_rotation", unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(yaw)))
    if scale is not None:
        comp.set_editor_property("relative_scale3d", unreal.Vector(*scale))


def set_skeletal(comp, sk):
    try:
        comp.set_skeletal_mesh_asset(sk)
    except Exception:
        comp.set_editor_property("skeletal_mesh_asset", sk)
