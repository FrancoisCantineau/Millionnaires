"""Unreal console: py endings_content.py [--dry] [--overwrite]

How the game can end, from Content/Python/ship_story/endings.py (no level is touched):
  /Game/30-Game_Settings/Data/Story/DA_Endings_Ship     the final decision, the epilogues

The lines on the captain's terminal and on the beacon come from story_content.py, Isadora Lenoir's signature from
sabotage_content.py. Explained in Docs/Fin/README.md. After a change of the texts: python3 Tools/CodeChecks/check_endings.py,
then this script with --overwrite.

Existing assets are left alone unless --overwrite. Output Log, LogPython, prefix [endings].
"""
import importlib
import os
import re
import sys

import game_text
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ship_story import endings, terminals  # noqa: E402

# The editor keeps modules between two runs: read the files again.
importlib.reload(endings)
importlib.reload(terminals)

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

STORY_DIR = "/Game/30-Game_Settings/Data/Story"

report = []
failures = []


def log(msg):
    unreal.log("[endings] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[endings] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# Helpers (same as story_content.py)
# --------------------------------------------------------------------------------------------
def pythonize(name):
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    name = re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name)
    return name.lower()


def setp(obj, name, value):
    for candidate in (name, pythonize(name)):
        try:
            obj.set_editor_property(candidate, value)
            return True
        except Exception:
            continue
    fail("cannot set %s.%s" % (type(obj).__name__, name))
    return False


def tag(name):
    t = unreal.GameplayTag()
    try:
        if t.import_text('(TagName="%s")' % name):
            return t
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is it in Config/Tags?)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    text_value = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if c.import_text(text_value):
            return c
    except Exception:
        pass
    fail("tag container %s could not be built" % (names,))
    return unreal.GameplayTagContainer()


def text(s):
    return game_text.text(s)


def make_asset(directory, name, cls):
    path = "%s/%s" % (directory, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("  = %s exists (use --overwrite to rebuild)" % path)
            return None
        asset = unreal.load_asset(path)
        if asset:
            return asset
    if DRY:
        log("  + would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", cls)
    except Exception:
        pass
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def save(asset):
    if asset and not DRY:
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)


def screen_text(s):
    """Shown by an old screen."""
    return text(terminals.plain(s))


def make_need(row):
    n = unreal.EndingNeed()
    setp(n, "Knows", tag(row["knows"]))
    setp(n, "NotAskedAt", list(row.get("not_at", [])))
    setp(n, "Missing", screen_text(row["missing"]))
    return n


def make_choice(row):
    c = unreal.EndingChoice()
    setp(c, "Id", row["id"])
    setp(c, "Label", screen_text(row["label"]))
    setp(c, "Confirm", screen_text(row["confirm"]))
    setp(c, "Result", screen_text(row["result"]))
    setp(c, "Places", list(row.get("places", [])))
    setp(c, "Needs", [make_need(n) for n in row.get("needs", [])])
    setp(c, "Tags", tags(*row["tags"]))
    if row.get("goes_to"):
        setp(c, "GoesTo", row["goes_to"])
    if row.get("ending"):
        setp(c, "Ending", row["ending"])
    return c


def make_stage(row):
    s = unreal.EndingStage()
    setp(s, "Id", row["id"])
    setp(s, "Title", screen_text(row["title"]))
    setp(s, "Body", screen_text(row["body"]))
    if row.get("tags"):
        setp(s, "Tags", tags(*row["tags"]))
    if row.get("teaches"):
        setp(s, "Teaches", tags(*row["teaches"]))
    if row.get("hours"):
        setp(s, "WaitHours", row["hours"])
        setp(s, "AfterWait", row["then"])
    setp(s, "Choices", [make_choice(c) for c in row.get("choices", [])])
    return s


def make_condition(fact, least, most):
    c = unreal.EndingCondition()
    setp(c, "Fact", fact)
    setp(c, "Min", least)
    setp(c, "Max", most)
    return c


def make_page(words, *conditions):
    p = unreal.EndingPage()
    setp(p, "Text", text(words))
    setp(p, "Conditions", [make_condition(*c) for c in conditions])
    return p


def make_epilogue(row):
    e = unreal.EndingEpilogue()
    setp(e, "Id", row["id"])
    setp(e, "Title", text(row["title"]))
    setp(e, "GoingOn", text(row["going_on"]))
    setp(e, "Pages", [make_page(*p) for p in row["pages"]])
    return e


def make_counter(fact, event, once):
    c = unreal.EndingCounter()
    setp(c, "Fact", fact)
    setp(c, "Event", event)
    setp(c, "bOncePerName", once)
    return c


def main():
    try:
        asset = make_asset(STORY_DIR, "DA_Endings_Ship", unreal.EndingScriptAsset)
        if asset:
            setp(asset, "StartsWith", tags(*endings.STARTS_WITH))
            setp(asset, "Stages", [make_stage(row) for row in endings.STAGES])
            setp(asset, "Epilogues", [make_epilogue(row) for row in endings.EPILOGUES])
            setp(asset, "Counters", [make_counter(*row) for row in endings.COUNTERS])
            save(asset)
            log("  + DA_Endings_Ship: %d stages, %d epilogues" % (len(endings.STAGES), len(endings.EPILOGUES)))
    except Exception as exc:
        fail("endings failed: %s" % exc)
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[endings] ! " + f)


main()
