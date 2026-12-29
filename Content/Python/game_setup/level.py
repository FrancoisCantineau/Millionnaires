"""Reads the level open in the editor for the checker (rules.py). Reads only: never places, moves or saves."""
import ast
import os
import re

import unreal

HERE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))


def tables(script, *names):
    """Tables of a content script, without running it (they are plain literals)."""
    with open(os.path.join(HERE, script + ".py"), encoding="utf-8") as f:
        tree = ast.parse(f.read())
    found = {node.targets[0].id: node.value for node in tree.body
             if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name)}
    return [ast.literal_eval(found[name]) for name in names]


# ---- Values ---------------------------------------------------------------------------------------

def prop(obj, name, default=None):
    """A property by its python name. The default when it cannot be read."""
    try:
        return obj.get_editor_property(name)
    except Exception:
        return default


def tag_names(value):
    """Names held by a FGameplayTag or a FGameplayTagContainer."""
    if value is None:
        return []
    try:
        names = re.findall(r'TagName="?([\w.]+)', value.export_text())
    except Exception:
        names = [str(prop(value, "tag_name", ""))]
    return [n for n in names if n and n != "None"]


def tag(obj, name):
    """Name of a tag property, "" when empty."""
    names = tag_names(prop(obj, name))
    return names[0] if names else ""


def tags(obj, name):
    return tag_names(prop(obj, name))


def under(name, parent):
    return name == parent or name.startswith(parent + ".")


def text(value):
    value = "" if value is None else str(value)
    return "" if value == "None" else value


def asset_name(value):
    try:
        return value.get_name() if value else ""
    except Exception:
        return ""


def has_mesh(component):
    return component is not None and bool(prop(component, "static_mesh") or prop(component, "skeletal_mesh_asset"))


# ---- The level ------------------------------------------------------------------------------------

class Level(object):
    def __init__(self):
        self.world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        self.name = self.world.get_name() if self.world else ""
        self.partitioned = self.load_everything()
        editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.actors = [a for a in editor.get_all_level_actors() if a]
        self.missing_classes = []

    def load_everything(self):
        """A World Partition level only shows what is loaded in the editor: load the rest, or it would look
        missing. True when the level streams its actors."""
        try:
            library = unreal.WorldPartitionBlueprintLibrary
            found = library.get_actor_descs()
            # Python returns the array alone, or (success, array), depending on the engine version.
            if isinstance(found, tuple):
                found = next((f for f in found if not isinstance(f, bool)), None)
            guids = [d.guid for d in found or []]
            if guids:
                library.load_actors(guids)
            return bool(guids)
        except Exception as exc:
            unreal.log_warning("[niveau] ! chargement des acteurs du niveau impossible (%s) : tout charger dans la fenêtre "
                               "World Partition avant de vérifier, sinon des acteurs posés sembleront absents" % exc)
            return False

    def cls(self, name):
        found = getattr(unreal, name, None)
        if found is None and name not in self.missing_classes:
            self.missing_classes.append(name)
        return found

    def find(self, name):
        """Placed actors of a class, children included."""
        cls = self.cls(name)
        return [a for a in self.actors if isinstance(a, cls)] if cls else []

    def carriers(self, name):
        """[(actor, component)] of a component class."""
        cls = self.cls(name)
        return [(a, c) for a in self.actors for c in a.get_components_by_class(cls)] if cls else []

    def component(self, actor, name):
        cls = self.cls(name)
        found = actor.get_components_by_class(cls) if cls else []
        return found[0] if found else None

    def inside(self, volume, actor):
        """Is an actor inside the Box of a volume? None when it cannot be told."""
        try:
            box = prop(volume, "box")
            local = box.get_world_transform().inverse_transform_location(actor.get_actor_location())
            size = box.get_unscaled_box_extent()
            return abs(local.x) <= size.x and abs(local.y) <= size.y and abs(local.z) <= size.z
        except Exception:
            return None

    def streams(self, actor):
        """Can this actor be unloaded when the player is far?"""
        return self.partitioned and bool(prop(actor, "is_spatially_loaded", False))


def blueprint_components(path):
    """Component templates of a Blueprint, its parents' included. None when it cannot be read."""
    try:
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            return None
        subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        library = unreal.SubobjectDataBlueprintFunctionLibrary
        handles = subsystem.k2_gather_subobject_data_for_blueprint(unreal.load_asset(path))
        return [o for o in (library.get_associated_object(library.get_data(h)) for h in handles) if o]
    except Exception:
        return None
