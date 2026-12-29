"""Unreal console: py sounds_setup.py [--dry] [--overwrite] [--reimport]

Makes the ship audible (compile the C++ first). No level is touched.

  /Game/10-Arts/Audio/Placeholder/<Group>/*       the placeholder sounds of SourceArt/Audio/Placeholder
  /Game/10-Arts/Audio/Placeholder/Attenuation/*   how far each kind of sound is heard
  /Game/10-Arts/Audio/Placeholder/Reverb/*        how each kind of place resounds
  /Game/30-Game_Settings/Data/Sound/DA_Sounds_Ship     which event / actor makes which sound
  /Game/30-Game_Settings/Data/Sound/DA_Ambience_*      beds and distant noises of each kind of place

It also fills the EMPTY sounds of the creature archetypes, service profiles and weapons: run
creature_setup.py, apex_creature_setup.py and service_setup.py before, or this one again after. A sound already chosen stays.
What makes which sound is in ship_sounds/table.py. Config/DefaultGame.ini already points at these paths.

--overwrite  rebuilds DA_Sounds_Ship, the ambiences, the attenuations and the reverbs from the table.
--reimport   imports the placeholder sounds again, OVER whatever replaced them. Without it, a sound
             that exists is never touched: a real recording imported on top of a placeholder is safe.
Summary in the Output Log (LogPython, prefix [sounds]). Written without the editor at hand: a property
that was renamed is reported and skipped, the rest goes on.
"""
import importlib
import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ship_sounds import table  # noqa: E402

importlib.reload(table)

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv
REIMPORT = "--reimport" in sys.argv

SOURCE_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()),
                          "SourceArt", "Audio", "Placeholder")
ATTENUATION_DIR = table.SOUND_DIR + "/Attenuation"
REVERB_DIR = table.SOUND_DIR + "/Reverb"

library = unreal.EditorAssetLibrary
problems = []


def log(msg):
    unreal.log("[sounds] " + msg)


def problem(msg):
    unreal.log_warning("[sounds] ! " + msg)
    problems.append(msg)


def set_props(obj, props):
    for key, value in props.items():
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            problem("%s.%s: %s" % (type(obj).__name__, key, exc))


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    problem("tag %s could not be made (is its plugin enabled?)" % name)
    return unreal.GameplayTag()


def make_tags(names):
    container = unreal.GameplayTagContainer()
    text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if container.import_text(text):
            return container
    except Exception:
        pass
    problem("tags %s could not be made" % ", ".join(names))
    return container


def vec2(pair):
    return unreal.Vector2D(float(pair[0]), float(pair[1]))


def ensure_asset(folder, name, asset_class, factory, props):
    """Creates the asset and sets props; an existing one is kept unless --overwrite."""
    path = folder + "/" + name
    exists = library.does_asset_exist(path)
    if exists and not OVERWRITE:
        return library.load_asset(path)
    if DRY:
        log("would write " + path)
        return library.load_asset(path) if exists else None
    asset = library.load_asset(path) if exists else \
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    if asset is None:
        problem("could not create " + path)
        return None
    set_props(asset, props() if callable(props) else props)
    library.save_asset(path, only_if_is_dirty=False)
    log("+ " + path)
    return asset


# ---- Attenuations and reverbs --------------------------------------------------------------------

def attenuation_settings(inner, outer, reverb_send):
    s = unreal.SoundAttenuationSettings()
    set_props(s, {
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND,
        "attenuation_shape_extents": unreal.Vector(inner, 0.0, 0.0),
        "falloff_distance": outer - inner,
        # Air eats the highs: what is far sounds dull.
        "attenuate_with_lpf": True,
        "lpf_radius_min": inner,
        "lpf_radius_max": outer,
        "lpf_frequency_at_min": 20000.0,
        "lpf_frequency_at_max": 2500.0,
        # Behind a wall: duller and quieter, never cut. Fear needs to be heard through doors.
        "enable_occlusion": True,
        "occlusion_low_pass_filter_frequency": 1100.0,
        "occlusion_volume_attenuation": 0.6,
        "occlusion_interpolation_time": 0.25,
        "enable_reverb_send": True,
        "reverb_send_method": unreal.ReverbSendMethod.LINEAR,
        "reverb_distance_min": inner,
        "reverb_distance_max": outer,
        "reverb_wet_level_min": reverb_send * 0.5,
        "reverb_wet_level_max": reverb_send,
    })
    return s


def make_attenuations():
    made = {}
    for name, (inner, outer, send) in table.ATTENUATIONS.items():
        made[name] = ensure_asset(
            ATTENUATION_DIR, "ATT_%s" % name.capitalize(), unreal.SoundAttenuation, unreal.SoundAttenuationFactory(),
            lambda i=inner, o=outer, r=send: {"attenuation": attenuation_settings(i, o, r)})
    return made


def make_reverbs():
    return {name: ensure_asset(REVERB_DIR, "RV_" + name, unreal.ReverbEffect, unreal.ReverbEffectFactory(), props)
            for name, props in table.REVERBS.items()}


# ---- Sounds ------------------------------------------------------------------------------------

class Sounds(object):
    def __init__(self, attenuations):
        self.attenuations = attenuations
        self.sound_class = library.load_asset(table.SOUND_CLASS)
        with open(os.path.join(SOURCE_DIR, "manifest.json"), encoding="utf-8") as f:
            self.manifest = json.load(f)
        self.cache = {}

    def path(self, name, file_name):
        return "%s/%s/%s" % (table.SOUND_DIR, self.manifest[name]["group"], file_name)

    def import_all(self):
        tasks, fresh = [], []
        for name, entry in self.manifest.items():
            for item in entry["files"]:
                path = self.path(name, item["name"])
                if library.does_asset_exist(path) and not REIMPORT:
                    continue
                task = unreal.AssetImportTask()
                set_props(task, {
                    "filename": os.path.join(SOURCE_DIR, entry["group"], item["name"] + ".wav"),
                    "destination_path": path.rsplit("/", 1)[0],
                    "destination_name": item["name"],
                    "replace_existing": True, "automated": True, "save": False,
                    "factory": unreal.SoundFactory(),
                })
                tasks.append(task)
                fresh.append((name, path))
        if DRY:
            log("would import %d sound file(s)" % len(tasks))
            return
        if tasks:
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        done = 0
        for name, path in fresh:
            wave = library.load_asset(path)
            if wave is None:
                problem("not imported: " + path)
                continue
            entry = self.manifest[name]
            props = {"looping": entry["loop"]}
            if self.sound_class:
                props["sound_class_object"] = self.sound_class
            attenuation = self.attenuations.get(entry["attenuation"])
            if attenuation:
                props["attenuation_settings"] = attenuation
            elif entry["attenuation"] != "2d":
                problem("%s: attenuation %s missing, the sound is heard everywhere" % (name, entry["attenuation"]))
            set_props(wave, props)
            library.save_asset(path, only_if_is_dirty=False)
            done += 1
        log("%d sound file(s) imported, %d already there" % (done, sum(len(e["files"]) for e in self.manifest.values()) - len(fresh)))

    def all(self, name):
        if name not in self.cache:
            waves = [library.load_asset(self.path(name, f["name"])) for f in self.manifest[name]["files"]]
            self.cache[name] = [w for w in waves if w]
            if not self.cache[name] and not DRY:
                problem("no sound for " + name)
        return self.cache[name]

    def one(self, name, index=0):
        waves = self.all(name)
        return waves[index % len(waves)] if waves else None

    def variations(self, name, volume=None, pitch=None):
        v = unreal.SoundVariations()
        props = {"sounds": self.all(name)}
        if volume:
            props["volume"] = vec2(volume)
        if pitch:
            props["pitch"] = vec2(pitch)
        set_props(v, props)
        return v


# ---- DA_Sounds_Ship ----------------------------------------------------------------------------

def make_struct(struct, entry, props):
    """entry: what the table adds, by property name; pairs become ranges."""
    for key, value in entry.items():
        props[key] = vec2(value) if isinstance(value, tuple) else value
    set_props(struct, props)
    return struct


def split(entry, *names):
    entry = dict(entry)
    return entry, [entry.pop(n, None) for n in names]


def make_event(sounds, entry):
    entry, (id_, tag, sound, place, tags, volume, pitch) = split(
        entry, "id", "tag", "sound", "place", "required_tags", "volume", "pitch")
    props = {"id": id_, "event_tag": make_tag(tag), "sound": sounds.variations(sound, volume, pitch),
             "placement": getattr(unreal.SoundReactionPlacement, place)}
    if tags:
        props["required_tags"] = make_tags(tags)
    set_exception(props, entry)
    return make_struct(unreal.SoundEventReaction(), entry, props)


def set_exception(props, entry):
    """except_class: whoever is or carries that class. Its plugin disabled = nobody to except."""
    path = entry.pop("except_class", None)
    found = unreal.load_class(None, path) if path else None
    if found:
        props["except_class"] = found


def native_class(path):
    found = unreal.load_class(None, path)
    if found is None:
        problem("%s not found: its plugin is disabled, or the class was renamed" % path)
    return found


def make_voice(sounds, entry):
    entry, (id_, target, mode, sound, value, value_range, volume, pitch, surfaces, landing) = split(
        entry, "id", "target", "mode", "sound", "value", "range", "volume", "pitch", "surfaces", "landing")
    target_class = native_class(target)
    if target_class is None:
        return None
    source = unreal.SoundValueSource()
    if value:
        kind = unreal.SoundValueKind.SPEED if value == "speed" else unreal.SoundValueKind.FUNCTION
        set_props(source, {"kind": kind})
        if value != "speed":
            set_props(source, {"function": value})
    if value_range:
        set_props(source, {"range": vec2(value_range)})
    props = {"id": id_, "target_class": target_class, "mode": getattr(unreal.SoundVoiceMode, mode),
             "sound": sounds.variations(sound, volume, pitch), "value": source}
    set_exception(props, entry)
    if landing:
        props["landing"] = sounds.variations(landing)
    if surfaces:
        floors = []
        for surface, name in surfaces.items():
            floor = unreal.SoundSurfaceVariations()
            set_props(floor, {"surface": surface, "sound": sounds.variations(name)})
            floors.append(floor)
        props["surfaces"] = floors
    return make_struct(unreal.SoundActorVoice(), entry, props)


def make_slots(sounds):
    slots = []
    for path, properties in table.SLOTS.items():
        target = native_class(path)
        if target is None:
            continue
        for name, sound in properties.items():
            slot = unreal.SoundSlotDefault()
            set_props(slot, {"target_class": target, "property": name, "sounds": sounds.all(sound)})
            slots.append(slot)
    return slots


def make_areas(reverbs):
    areas = []
    for zone, reverb, volume, floor in table.AREAS:
        area = unreal.SoundArea()
        set_props(area, {"area": make_tag(zone), "reverb": reverbs.get(reverb), "reverb_volume": volume,
                         "floor_surface": floor})
        areas.append(area)
    return areas


def data_factory(asset_class):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", asset_class)
    return factory


def make_reaction_set(sounds, reverbs):
    return ensure_asset(table.DATA_DIR, "DA_Sounds_Ship", unreal.SoundReactionSet, data_factory(unreal.SoundReactionSet),
                        lambda: {"events": [make_event(sounds, e) for e in table.EVENTS],
                                 "voices": [v for v in (make_voice(sounds, e) for e in table.VOICES) if v],
                                 "slot_defaults": make_slots(sounds),
                                 "areas": make_areas(reverbs)})


# ---- Ambiences ---------------------------------------------------------------------------------

def make_bed(sounds, entry):
    layer = unreal.AmbienceBedLayer()
    set_props(layer, {"sound": sounds.one(entry["sound"]), "volume": entry["volume"],
                      "tension_range": vec2(entry["tension"]), "tension_fade": entry["fade"],
                      "pitch_at_max_tension": entry["pitch"], "duck_during_peak": entry["duck"]})
    return layer


def make_scares(sounds, entry):
    """One scare per variation: a scare holds a single sound."""
    waves = sounds.all(entry["sound"])
    scares = []
    for index, wave in enumerate(waves):
        s = unreal.AmbienceScare()
        name = entry["sound"].replace("scare_", "")
        set_props(s, {"name": name if len(waves) == 1 else "%s_%d" % (name, index + 1), "sound": wave,
                      "weight": entry["weight"] / len(waves), "tension_range": vec2(entry["tension"]),
                      "placement": getattr(unreal.AmbienceScarePlacement, entry["placement"]),
                      "distance": vec2(entry["distance"]), "volume_range": vec2(entry["volume"]),
                      "cooldown": entry["cooldown"] * len(waves), "tension_impulse": entry["impulse"],
                      "allowed_while_relaxing": entry["calm"]})
        scares.append(s)
    return scares


def make_ambiences(sounds):
    for name, entry in table.AMBIENCES.items():
        ensure_asset(table.DATA_DIR, "DA_Ambience_" + name, unreal.AmbienceProfile, data_factory(unreal.AmbienceProfile),
                     lambda e=entry: {"beds": [make_bed(sounds, b) for b in e["beds"]],
                                      "scares": [s for x in e["scares"] for s in make_scares(sounds, x)],
                                      "scare_interval_calm": vec2(e["pace"][0]),
                                      "scare_interval_tense": vec2(e["pace"][1])})


# ---- Empty sounds of existing data assets ----------------------------------------------------------

def assets_in(folder, class_name):
    wanted = getattr(unreal, class_name, None)
    if wanted is None or not library.does_directory_exist(folder):
        log("nothing to fill in %s (no %s there yet)" % (folder, class_name))
        return
    for path in library.list_assets(folder, recursive=True, include_folder=False):
        asset = library.load_asset(path.split(".")[0])
        if isinstance(asset, wanted):
            yield path.split(".")[0], asset


def fill(target, key, value):
    """Sets key on target if it is empty. True if something changed."""
    try:
        current = target.get_editor_property(key)
        if (len(current) if isinstance(value, list) else current) or not value:
            return False
        if not DRY:
            target.set_editor_property(key, value)
        return True
    except Exception as exc:
        problem("%s.%s: %s" % (type(target).__name__, key, exc))
        return False


def report_filled(path, count):
    if count:
        if not DRY:
            library.save_asset(path, only_if_is_dirty=False)
        log("%s %d empty sound(s) of %s" % ("would fill" if DRY else "filled", count, path))


def fill_creatures(sounds):
    for path, asset in assets_in(table.CREATURE_DIR, "CreatureArchetype"):
        cries = asset.get_editor_property("sounds")     # a copy of the struct: written back below
        wanted_cries = table.CREATURE_OWN_SOUNDS.get(path.rsplit("/", 1)[1], table.CREATURE_SOUNDS)
        count = sum(fill(cries, key, sounds.one(name)) for key, name in wanted_cries.items())
        if count and not DRY:
            set_props(asset, {"sounds": cries})
        for behavior in asset.get_editor_property("behaviors"):
            for class_name, props in table.CREATURE_BEHAVIORS.items():
                wanted = getattr(unreal, class_name, None)
                if wanted and isinstance(behavior, wanted):
                    count += sum(fill(behavior, key, sounds.all(name) if key.endswith("sounds") else sounds.one(name))
                                 for key, name in props.items())
        report_filled(path, count)


def fill_services(sounds):
    for path, asset in assets_in(table.SERVICE_DIR, "ServiceAutomatonProfile"):
        count = sum(fill(asset, key, sounds.one(name)) for key, name in table.SERVICE_SOUNDS.items())
        for group in ("requests", "idle_routines", "malfunction_routines"):
            for entry in asset.get_editor_property(group):
                for step in entry.get_editor_property("tasks"):
                    for key, name in table.SERVICE_TASKS.get(type(step).__name__, {}).items():
                        count += fill(step, key, sounds.one(name))
        report_filled(path, count)


def fill_weapons(sounds):
    for index, (path, asset) in enumerate(assets_in(table.WEAPON_DIR, "WeaponData")):
        melee = asset.get_editor_property("weapon_type") == unreal.WeaponType.MELEE
        count = fill(asset, "attack_sound", sounds.one(table.MELEE_SOUND if melee else table.WEAPON_SOUND, index))
        for key, name in (table.MELEE_SOUNDS if melee else table.RANGED_SOUNDS).items():
            count += fill(asset, key, sounds.one(name))
        report_filled(path, count)


def main():
    if getattr(unreal, "SoundReactionSet", None) is None:
        problem("SoundReactionSet not found: compile the project with the SoundReactions plugin first")
        return
    if not os.path.isfile(os.path.join(SOURCE_DIR, "manifest.json")):
        problem("no placeholder sounds in %s: run python3 Tools/Sounds/make_sounds.py" % SOURCE_DIR)
        return
    sounds = Sounds(make_attenuations())
    sounds.import_all()
    make_reaction_set(sounds, make_reverbs())
    if getattr(unreal, "AmbienceProfile", None):
        make_ambiences(sounds)
    fill_creatures(sounds)
    fill_services(sounds)
    fill_weapons(sounds)
    log("done, %d problem(s). In game: sounds.debug, sounds.list, atmo.* (Docs/Sons/README.md)" % len(problems))


main()
