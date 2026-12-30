"""Helpers of the test gallery builder: spawning, plain boxes, labels, tags, classes, report.

Everything the builder places is tagged TestGallery and wiped on the next run, so the level can be
rebuilt at will. Nothing here depends on an asset pack: walls are engine cubes.
"""
import os

import unreal

TAG = "TestGallery"
CUBE = "/Engine/BasicShapes/Cube.Cube"          # 100 cm cube, pivot at its centre
CYLINDER = "/Engine/BasicShapes/Cylinder.Cylinder"
SPHERE = "/Engine/BasicShapes/Sphere.Sphere"
FLOOR_MAT = "/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"

report = []      # (bay, level, message): level "ok", "warn", "todo"


def log(msg):
    unreal.log("[TestGallery] " + msg)


def note(bay, level, msg):
    report.append((bay, level, msg))
    if level != "ok":
        unreal.log_warning("[TestGallery] %s: %s" % (bay, msg))


def tag(name):
    """FGameplayTag from its name ('' gives an empty tag)."""
    t = unreal.GameplayTag()
    if name and not t.import_text('(TagName="%s")' % name):
        log("Unknown gameplay tag %s" % name)
    return t


def tags(*names):
    c = unreal.GameplayTagContainer()
    text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names if n)
    if names and not c.import_text(text):
        log("Bad tag container %s" % (names,))
    return c


def pythonize(name):
    out = ""
    for i, ch in enumerate(name):
        if ch.isupper() and i > 0 and (not name[i - 1].isupper() or (i + 1 < len(name) and name[i + 1].islower())):
            out += "_"
        out += ch.lower()
    return out[2:] if out.startswith("b_") else out


def setp(obj, name, value):
    """set_editor_property with the C++ name or its python name; False (and a log) if it fails."""
    if obj is None:
        return False
    for key in (name, pythonize(name)):
        try:
            obj.set_editor_property(key, value)
            return True
        except Exception:
            continue
    log("cannot set %s.%s" % (obj.get_class().get_name(), name))
    return False


def native_class(module, name):
    """A C++ class by module and name (None if its plugin is disabled)."""
    try:
        return unreal.load_class(None, "/Script/%s.%s" % (module, name))
    except Exception:
        return None


def bp_class(path):
    """A Blueprint class by asset path (None if missing)."""
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        return None
    return unreal.EditorAssetLibrary.load_blueprint_class(path)


def asset(path):
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None


class Placer(object):
    """Spawns and files actors under TestGallery/<bay> in the Outliner."""

    def __init__(self):
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.bay = "Hub"
        self.count = 0
        self.cube = unreal.load_asset(CUBE)
        self.mat = unreal.load_asset(FLOOR_MAT)

    def at(self, bay):
        self.bay = bay
        return self

    def clear(self):
        removed = 0
        for a in self.actors.get_all_level_actors():
            if unreal.Name(TAG) in a.tags:
                self.actors.destroy_actor(a)
                removed += 1
        return removed

    def finish(self, actor, label, extra_tags=()):
        actor.tags = [unreal.Name(TAG)] + [unreal.Name(t) for t in extra_tags]
        actor.set_folder_path(unreal.Name("TestGallery/" + self.bay))
        self.count += 1
        actor.set_actor_label("%s_%s_%03d" % (self.bay, label, self.count))
        return actor

    def spawn(self, cls, loc, yaw=0.0, label="Actor", scale=None, props=None, extra_tags=()):
        """Spawns cls at loc; props = {name: value} set after spawn. None (and a report line) if it fails."""
        if cls is None:
            note(self.bay, "warn", "%s: class missing (plugin disabled or Blueprint absent)" % label)
            return None
        a = self.actors.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
        if a is None:
            note(self.bay, "warn", "%s: spawn failed" % label)
            return None
        if scale:
            a.set_actor_scale3d(unreal.Vector(*scale))
        for k, v in (props or {}).items():
            setp(a, k, v)
        return self.finish(a, label, extra_tags)

    def native(self, module, name, loc, yaw=0.0, label=None, **kw):
        return self.spawn(native_class(module, name), loc, yaw, label or name, **kw)

    def bp(self, path, loc, yaw=0.0, label=None, **kw):
        return self.spawn(bp_class(path), loc, yaw, label or path.rsplit("/", 1)[-1], **kw)

    def box(self, center, size, label="Box", yaw=0.0, material=None, collision=True):
        """A plain box: center (cm), size (cm)."""
        a = self.actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*center),
                                               unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
        comp = a.static_mesh_component
        comp.set_static_mesh(self.cube)
        comp.set_material(0, material or self.mat)
        a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
        if not collision:
            comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        return self.finish(a, label)

    def physics_box(self, center, size, label="Prop"):
        """A small loose box that simulates physics (gravity tests, noise)."""
        a = self.box(center, size, label)
        comp = a.static_mesh_component
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_simulate_physics(True)
        return a

    def label(self, loc, text, yaw=0.0, size=22.0, color=(1.0, 0.85, 0.3)):
        """A floating text (bay names, console commands). Faces +X rotated by yaw."""
        a = self.actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(*loc),
                                               unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
        comp = a.text_render
        comp.set_editor_property("text", text)
        comp.set_editor_property("world_size", size)
        comp.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
        comp.set_editor_property("text_render_color", unreal.Color(int(color[0] * 255), int(color[1] * 255), int(color[2] * 255), 255))
        return self.finish(a, "Label")

    def light(self, loc, intensity=12.0, radius=1600.0, color=(1.0, 0.95, 0.85)):
        """A movable point light (Lumen, like the rest of the game)."""
        a = self.actors.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*loc), unreal.Rotator())
        comp = a.point_light_component
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        comp.set_editor_property("intensity", intensity)
        comp.set_editor_property("attenuation_radius", radius)
        comp.set_editor_property("light_color", unreal.Color(int(color[0] * 255), int(color[1] * 255), int(color[2] * 255), 255))
        return self.finish(a, "Light")

    def brush_volume(self, cls, center, size, label="Volume", props=None):
        """A brush volume (physics volume, territory...) sized as a box. Falls back to a report line
        asking to size it by hand when the cube brush cannot be built from Python."""
        a = self.spawn(cls, center, 0.0, label, props=props)
        if a is None:
            return None
        try:
            builder = unreal.CubeBuilder()
            builder.set_editor_property("x", size[0])
            builder.set_editor_property("y", size[1])
            builder.set_editor_property("z", size[2])
            world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
            if not builder.build(world, a):
                raise RuntimeError("build returned false")
        except Exception as exc:
            note(self.bay, "todo", "%s: size the brush by hand (Brush Settings, %d x %d x %d cm): %s"
                 % (label, size[0], size[1], size[2], exc))
        return a


def component(actor, cls_name):
    """First component of a class (by python class name) on an actor, or None."""
    cls = getattr(unreal, cls_name, None)
    if actor is None or cls is None:
        return None
    return actor.get_component_by_class(cls)


def add_component(actor, cls_name, label, bay):
    """Adds a component to a placed actor (kept in the level). None and a report line if it fails."""
    cls = getattr(unreal, cls_name, None)
    if actor is None or cls is None:
        note(bay, "warn", "%s: class missing" % cls_name)
        return None
    try:
        subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        handles = subsystem.k2_gather_subobject_data_for_instance(actor)
        params = unreal.AddNewSubobjectParams(parent_handle=handles[0], new_class=cls)
        handle, why = subsystem.add_new_subobject(params)
        if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(handle):
            raise RuntimeError(why)
        subsystem.rename_subobject(handle, unreal.Text(label))
        return actor.get_component_by_class(cls)
    except Exception as exc:
        note(bay, "todo", "Add a %s component to %s by hand (%s)" % (cls_name, actor.get_actor_label(), exc))
        return None


def write_report(path_dir):
    os.makedirs(path_dir, exist_ok=True)
    path = os.path.join(path_dir, "report.txt")
    with open(path, "w", encoding="utf-8") as f:
        for bay, level, msg in report:
            f.write("[%s] %s: %s\n" % (level, bay, msg))
    log("Report: %s (%d line(s), %d to check)" % (path, len(report), sum(1 for r in report if r[1] != "ok")))
    return path
