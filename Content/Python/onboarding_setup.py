"""Unreal console: py onboarding_setup.py [--dry] [--overwrite]

Creates the tutorial of Millionnaires (plugin Onboarding), in French, from Content/Python/first_shift:
  - DA_Speaker_Meridian, DA_Speaker_Mara: who talks on the radio (DialogueSystem);
  - DA_Lesson_*: one lesson per thing to understand (first_shift/lessons.py);
  - DA_Scenario_PremierQuart: the first half hour, beat by beat (first_shift/scenario.py).
Keeps an asset that is already there. --overwrite writes the lessons and the scenario again (changes made by hand
on them are lost; the speakers are kept) and deletes the lessons that no longer exist. Summary in the Output Log
(category LogPython). If a property was renamed, the line is reported and skipped, the rest goes on.

Change a text or a delay in first_shift, run Tools/CodeChecks/check_onboarding.py, then this script with --overwrite.

Assets in /Game/30-Game_Settings/Data/Onboarding. Settings are already in Config/DefaultGame.ini
([/Script/Onboarding.OnboardingSettings], [/Script/OnboardingDialogueBridge.OnboardingVoicesSettings]).
What the level must have: Docs/Onboarding/README.md (anchors and volumes; everything works without them, with fewer
things blinking).
"""
import importlib
import sys

import game_text
import unreal

import first_shift.lessons
import first_shift.scenario
import first_shift.words

for module in (first_shift.words, first_shift.lessons, first_shift.scenario):
    importlib.reload(module)            # the editor keeps modules between two runs
from first_shift.lessons import GONE, LESSONS  # noqa: E402
from first_shift.scenario import BEATS, SCENARIO_ID, TITLE  # noqa: E402
from first_shift.words import A, L  # noqa: E402

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Onboarding"
INPUT_DIR = "/Game/30-Game_Settings/Input/Actions"

report = []


def log(msg):
    unreal.log("[onboarding] " + msg)
    report.append(msg)


# --- Helpers (same as crew_moments_setup.py) ---------------------------------------------------

def make_tag(name):
    tag = unreal.GameplayTag()
    if not name:
        return tag
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return unreal.GameplayTag()


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    if not names:
        return container
    try:
        if container.import_text("(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)):
            return container
    except Exception:
        pass
    log("  ! could not build tag container %s: set it by hand" % ", ".join(names))
    return unreal.GameplayTagContainer()


TEXT_KEYS = {"text", "title", "summary", "screen_text", "speaker_name", "subtitle", "caller_name", "display_name"}


def set_props(obj, props):
    for key, value in props.items():
        if key in TEXT_KEYS and isinstance(value, str):
            value = game_text.text(value)
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            name = obj.get_class().get_name() if hasattr(obj, "get_class") else type(obj).__name__
            log("  ! %s.%s: %s" % (name, key, exc))


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def make_asset(name, cls, rewrite=True):
    path = DATA_DIR + "/" + name
    exists = unreal.EditorAssetLibrary.does_asset_exist(path)
    if exists and not (OVERWRITE and rewrite):
        log("%s already exists, kept as is" % name)
        return None
    if DRY:
        log("would %s %s" % ("write again" if exists else "create", name))
        return None
    if exists:
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DATA_DIR, cls, factory)


def input_action(name):
    if not name:
        return None
    path = INPUT_DIR + "/" + name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        log("  ! input action %s not found: the hint shows '?' for its key" % path)
        return None
    return unreal.load_asset(path)


# --- From the words of first_shift to Unreal ----------------------------------------------------
# The outer of instanced objects (conditions, actions) must be the asset being built.
OUTER = [None]


def new(cls_name, **props):
    cls = getattr(unreal, cls_name, None)
    if cls is None:
        log("  ! %s not found (plugin or bridge disabled?): skipped" % cls_name)
        return None
    obj = unreal.new_object(cls, outer=OUTER[0])
    set_props(obj, props)
    return obj


def line(text, speaker="Meridian"):
    value = unreal.OnboardingLine()
    if text:
        set_props(value, {"speaker_id": unreal.Name(speaker), "speaker_name": "MERIDIAN" if speaker == "Meridian" else speaker,
                          "text": text, "priority": 60})
    return value


def condition(c):
    kind = c["is"]
    if kind == "dark":
        return new("OnboardingCondition_PlayerInDarkness")
    if kind == "hurt":
        return new("OnboardingCondition_PlayerHealthBelow", share=c["share"])
    if kind == "before":
        return new("OnboardingCondition_BeforeBeat", beat_id=unreal.Name(c["beat"]))
    if kind == "between":
        return new("OnboardingCondition_BetweenEvents", since=tag_container(*c["since"]), until=tag_container(*c["until"]), for_seconds=c["seconds"])
    inner = condition(c["of"])      # "not"
    return new("OnboardingCondition_Not", condition=inner) if inner else None


def trigger(t):
    value = unreal.OnboardingTrigger()
    if t["on"] == "event":
        set_props(value, {"kind": unreal.OnboardingTriggerKind.EVENT, "event_tag": make_tag(t["tag"]), "required_tags": tag_container(*t["required"])})
        if t["name"]:
            set_props(value, {"required_name": unreal.Name(t["name"])})
    elif t["on"] == "input":
        set_props(value, {"kind": unreal.OnboardingTriggerKind.INPUT, "input_tag": make_tag(t["tag"])})
    else:
        set_props(value, {"kind": unreal.OnboardingTriggerKind.CONDITION, "sustain_seconds": t["sustain"]})
        inner = condition(t["condition"])
        if inner:
            set_props(value, {"condition": inner})
    return value


def triggers(entries):
    return [trigger(t) for t in entries]


def hint_step(h):
    value = unreal.OnboardingHintStep()
    set_props(value, {"delay_seconds": h["after"], "line": line(h["say"]), "highlight_anchors": tag_container(*h["show"]),
                      "screen_seconds": h["seconds"]})
    if h["screen"]:
        set_props(value, {"screen_text": h["screen"]})
    action = input_action(h["key"])
    if action:
        set_props(value, {"input_action": action})
    return value


def lesson_props(e):
    props = {
        "lesson_tag": make_tag(L + e["id"]), "title": e["title"], "summary": e["guide"] or "", "guide_order": e["order"],
        "priority": e["priority"], "prerequisites": tag_container(*[L + p for p in e["after"]]),
        "opens_on_opportunity": e["alone"], "opportunities": triggers(e["when"]), "close_when": triggers(e["close"]),
        "struggles": triggers(e["stuck"]), "hold_while": [c for c in map(condition, e["hold"]) if c],
        "opportunity_lasts_seconds": e["lasts"], "ignore_quiet": e["urgent"],
        "proofs": triggers(e["proof"]), "count_proofs_before_opening": not e["fresh"],
        "hints": [hint_step(h) for h in e["hints"]], "repeat_last_step_seconds": e["repeat"][0], "max_repeats": e["repeat"][1],
        "acknowledge": line(e["ack"]), "acknowledge_only_after_hint": not e["ack_always"],
    }
    action = input_action(e["key"])
    if action:
        props["summary_action"] = action
    if e["reminder"]:
        props.update(reminder_after_seconds=e["reminder"][0], reminder=hint_step(e["reminder"][1]))
    return props


def intercom_line(text):
    value = unreal.IntercomLine()
    set_props(value, {"subtitle": text})
    return value


def call_action(a):
    action = new("OnboardingAction_IntercomCall", caller_id=unreal.Name(a["caller"]), caller_name=a["name"], opening=intercom_line(a["opening"]),
                 attempts=4, origin_anchor=make_tag(A + "Console.Intercom"), run_when_resumed=True,
                 radio_line=line(a["opening"], a["caller"]), no_call_cue=unreal.Name(a["missed_cue"]))
    if action is None:
        return None
    try:
        answers = unreal.Map(unreal.GameplayTag, unreal.IntercomLine)
        for tag, text in a["answers"].items():
            answers[make_tag(tag)] = intercom_line(text)
        action.set_editor_property("answers", answers)
    except Exception as exc:
        log("  ! answers of %s: %s (fill them by hand: %s)" % (a["name"], exc, "; ".join("%s = %s" % kv for kv in a["answers"].items())))
    return action


def action(a):
    if a["do"] == "say":
        return new("OnboardingAction_Say", line=line(a["text"]))
    if a["do"] == "cue":
        # Skipping the opening must still bring the first mission.
        return new("OnboardingAction_PublishEvent", event_tag=make_tag("Event.Onboarding.Cue"), name=unreal.Name(a["name"]),
                   run_when_skipped=a["name"] in KEEP_WHEN_SKIPPED)
    return call_action(a)


KEEP_WHEN_SKIPPED = ("PremiereMission", "PremieresOffres")


def actions(entries):
    return [x for x in map(action, entries) if x]


def beat_struct(b):
    value = unreal.OnboardingBeat()
    set_props(value, {"beat_id": unreal.Name(b["id"]), "title": b["title"], "lessons": tag_container(*[L + x for x in b["lessons"]]),
                      "on_started": actions(b["start"]), "on_completed": actions(b["end"]), "complete_when": triggers(b["until"]),
                      "wait_for_lessons": b["wait"], "min_seconds": b["least"], "max_seconds": b["most"], "delay_after": b["then"]})
    return value


# --- Main --------------------------------------------------------------------------------------

def lesson_asset(lesson_id):
    return "DA_Lesson_" + lesson_id.replace(".", "")


def main():
    for needed in ("OnboardingLesson", "OnboardingScenario", "DialogueSpeaker"):
        if getattr(unreal, needed, None) is None:
            log("! %s not found: compile the project with the Onboarding and DialogueSystem plugins first" % needed)
            return
    if not DRY:
        unreal.EditorAssetLibrary.make_directory(DATA_DIR)

    for name, display, color in (("DA_Speaker_Meridian", "MERIDIAN", unreal.LinearColor(0.55, 0.8, 1.0, 1.0)),
                                 ("DA_Speaker_Mara", "Mara", unreal.LinearColor(1.0, 0.75, 0.45, 1.0))):
        asset = make_asset(name, unreal.DialogueSpeaker, rewrite=False)
        if asset:
            set_props(asset, {"display_name": display, "name_color": color})
            save(DATA_DIR + "/" + name)
            log("created %s" % name)

    for entry in LESSONS:
        name = lesson_asset(entry["id"])
        asset = make_asset(name, unreal.OnboardingLesson)
        if not asset:
            continue
        OUTER[0] = asset
        set_props(asset, lesson_props(entry))
        save(DATA_DIR + "/" + name)
        log("wrote %s" % name)

    asset = make_asset("DA_Scenario_PremierQuart", unreal.OnboardingScenario)
    if asset:
        OUTER[0] = asset
        set_props(asset, {"scenario_id": unreal.Name(SCENARIO_ID), "title": TITLE, "beats": [beat_struct(b) for b in BEATS]})
        save(DATA_DIR + "/DA_Scenario_PremierQuart")
        log("wrote DA_Scenario_PremierQuart (%d beats)" % len(BEATS))

    for old in GONE:
        path = DATA_DIR + "/" + lesson_asset(old)
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            if OVERWRITE and not DRY:
                unreal.EditorAssetLibrary.delete_asset(path)
                log("deleted %s: this lesson no longer exists" % path)
            else:
                log("  ! %s: this lesson no longer exists, --overwrite deletes it" % path)

    problems = [r for r in report if r.strip().startswith("!")]
    log("done: %d line(s), %d problem(s). Next: anchors and volumes in the level (Docs/Onboarding/README.md)." % (len(report), len(problems)))


main()
