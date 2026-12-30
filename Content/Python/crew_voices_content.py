"""Unreal console: py crew_voices_content.py [--dry] [--overwrite]

Gives the crew its words (plugin CrewVoices):
  - DA_Speaker_*: name and subtitle colour of Ilya, Sofia, Théo, Nadia, Bram and the Officer
    (Mara and MERIDIAN: onboarding_setup.py);
  - DA_CrewVoices_FR: the book, every line of crew_voices/lines_*.py.

Changed some lines? Run it again with --overwrite: the book is rebuilt, the speakers too.
Recorded a voice? Import it in VOICE_DIR under the name given by Tools/Voices/make_script.py (VO_...), then run
this again with --overwrite: it is found by its name. A line without a sound stays a subtitle.

Settings: Config/DefaultGame.ini ([/Script/CrewVoices.CrewVoicesSettings] and the voices of each bridge).
"""
import importlib
import os
import sys

import game_text
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from crew_voices import book, lines_tu, table  # noqa: E402

# The editor keeps modules between two runs: read the files again.
importlib.reload(table)
importlib.reload(lines_tu)
for _name in book.FILES:
    importlib.reload(importlib.import_module("crew_voices." + _name))
importlib.reload(book)

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Crew"
VOICE_DIR = "/Game/30-Game_Settings/Data/Crew/Voices"

report = []
problems = []


def log(msg):
    unreal.log("[crew voices] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[crew voices] ! " + msg)
    problems.append(msg)


def setp(obj, name, value):
    try:
        obj.set_editor_property(name, value)
    except Exception as exc:  # a renamed property must not stop the rest
        fail("%s.%s: %s" % (type(obj).__name__, name, exc))


def make_struct(cls, **props):
    value = cls()
    for name, prop in props.items():
        setp(value, name, prop)
    return value


def tag(name):
    value = unreal.GameplayTag()
    try:
        if value.import_text('(TagName="%s")' % name):
            return value
    except Exception:
        pass
    fail("gameplay tag %s could not be built (does it exist in Config/Tags?)" % name)
    return unreal.GameplayTag()


def tags(names):
    value = unreal.GameplayTagContainer()
    if not names:
        return value
    try:
        if value.import_text("(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)):
            return value
    except Exception:
        pass
    fail("tag container %s could not be built" % ", ".join(names))
    return unreal.GameplayTagContainer()


def make_asset(name, cls):
    path = DATA_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("%s already exists, kept as is (--overwrite to rebuild)" % name)
            return None
        return None if DRY else unreal.load_asset(path)
    if DRY:
        log("would create %s" % name)
        return None
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DATA_DIR, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def save(name):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(DATA_DIR + "/" + name, only_if_is_dirty=False)


PLACES = {None: unreal.CrewVoicePlace.UNKNOWN, "Home": unreal.CrewVoicePlace.HOME, "Away": unreal.CrewVoicePlace.AWAY}
LISTENERS = {"Anyone": unreal.CrewVoiceListener.ANYONE, "Starter": unreal.CrewVoiceListener.STARTER, "Crew": unreal.CrewVoiceListener.CREW}


def build_speakers():
    for char_id, short, _always, color, _direction in table.CHARACTERS:
        if color is None:
            continue  # made by onboarding_setup.py
        name = "DA_Speaker_" + char_id
        asset = make_asset(name, unreal.DialogueSpeaker)
        if asset:
            setp(asset, "display_name", game_text.text(short[0].upper() + short[1:]))
            setp(asset, "name_color", unreal.LinearColor(color[0], color[1], color[2], 1.0))
            save(name)
            log("made %s" % name)


def build_lines(entry):
    voices = 0
    lines = []
    for index, (speaker, words) in enumerate(entry["lines"]):
        line = make_struct(unreal.CrewVoiceLine, text=game_text.text(words))
        if speaker:
            setp(line, "speaker", unreal.Name(speaker))
        voice = VOICE_DIR + "/" + book.voice_name(entry, index)
        if book.voice_of(entry, index) and unreal.EditorAssetLibrary.does_asset_exist(voice):
            setp(line, "voice", unreal.load_asset(voice))
            voices += 1
        lines.append(line)
    return lines, voices


def build_entry(entry):
    lines, voices = build_lines(entry)
    value = make_struct(unreal.CrewVoiceEntry, id=unreal.Name(entry["id"]), situation=unreal.Name(entry["situation"]),
                        about=tags(entry["about"]), listener=LISTENERS[entry["listener"]],
                        min_stress01=entry["stress"][0], max_stress01=entry["stress"][1],
                        from_time=entry["from"], once=entry["once"], weight=entry["weight"], lines=lines)
    if entry["subject"]:
        setp(value, "subject", unreal.Name(entry["subject"]))
    if entry["me"]:
        setp(value, "listener_id", unreal.Name(entry["me"]))
    return value, voices


def build_book():
    asset = make_asset("DA_CrewVoices_FR", unreal.CrewVoiceBook)
    if not asset:
        return
    setp(asset, "characters", [make_struct(unreal.CrewVoiceCharacter, id=unreal.Name(c[0]), short_name=game_text.text(c[1]), always_there=c[2], direction=c[4])
                               for c in table.CHARACTERS])
    setp(asset, "triggers", [make_struct(unreal.CrewVoiceTrigger, event=tag(t[0]), situation=unreal.Name(t[1]), place=PLACES[t[2]], chance=t[3],
                                         first_is_certain=t[4], cooldown_seconds=float(t[5]), delay_seconds=float(t[6]), priority=t[7])
                             for t in table.TRIGGERS])
    setp(asset, "hushes", [make_struct(unreal.CrewVoiceHush, event=tag(h[0]), seconds=h[1]) for h in table.HUSHES])
    built = [build_entry(entry) for entry in book.entries()]
    setp(asset, "entries", [value for value, _voices in built])
    s = table.SETTINGS
    setp(asset, "repeat_seconds", s["RepeatSeconds"])
    setp(asset, "chatter_below", s["ChatterBelow"])
    setp(asset, "chatter_gap_seconds", s["ChatterGapSeconds"])
    setp(asset, "mute_stress01", s["MuteStress01"])
    setp(asset, "mute_chance", s["MuteChance"])
    setp(asset, "idle_situation", unreal.Name(s["IdleSituation"]))
    setp(asset, "idle_seconds", unreal.Vector2D(*table.IDLE_SECONDS))
    save("DA_CrewVoices_FR")
    log("made DA_CrewVoices_FR: %d entries, %d recorded voice(s)" % (len(built), sum(voices for _value, voices in built)))


def main():
    for needed in ("CrewVoiceBook", "DialogueSpeaker"):
        if getattr(unreal, needed, None) is None:
            fail("%s not found: compile the project with the CrewVoices and DialogueSystem plugins first" % needed)
            return
    if not DRY:
        unreal.EditorAssetLibrary.make_directory(DATA_DIR)
    build_speakers()
    build_book()
    log("done, %d problem(s)" % len(problems))


main()
