"""Unreal console: py story_content.py [--dry] [--overwrite]

The story of the ship, from Content/Python/ship_story (no level is touched):
  /Game/30-Game_Settings/Data/Story/DA_Story_Ship              every fragment and every question
  /Game/30-Game_Settings/Data/Terminals/DA_Terminal_*          Hydroponics, Infirmary, Concierge, Security, Captain, Beacon

The engineering terminal comes from terminals_content.py, with files of the same story. What to place by hand, and
what really happened: Docs/Histoire/README.md. After a change of the texts: python3 Tools/CodeChecks/check_story.py,
then this script AND terminals_content.py with --overwrite.

Existing assets are left alone unless --overwrite. Output Log, LogPython, prefix [story].
"""
import importlib
import os
import re
import sys

import game_text
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ship_story import table, terminals  # noqa: E402

# The editor keeps modules between two runs: read the files again.
importlib.reload(table)
importlib.reload(terminals)

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

STORY_DIR = "/Game/30-Game_Settings/Data/Story"
TERMINAL_DIR = "/Game/30-Game_Settings/Data/Terminals"

report = []
failures = []


def log(msg):
    unreal.log("[story] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[story] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# Helpers (same as terminals_content.py)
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


def kind(name):
    return getattr(unreal.TerminalEntryKind, name)


def lock(code="", knowledge=None, rights=(), hint="", lock_id=None, attempts=3, lockout=30.0):
    l = unreal.TerminalLock()
    setp(l, "Code", code)
    if knowledge:
        setp(l, "CodeKnowledge", tag(knowledge))
    if rights:
        setp(l, "RequiredRights", tags(*rights))
    if hint:
        setp(l, "Hint", text(hint))
    if lock_id:
        setp(l, "LockId", lock_id)
    setp(l, "MaxAttempts", attempts)
    setp(l, "LockoutSeconds", lockout)
    return l


def entry(label, k, target=None, cmd=None, lck=None, confirm="", revealed_by=None):
    e = unreal.TerminalEntry()
    setp(e, "Label", text(label))
    setp(e, "Kind", kind(k))
    if target:
        setp(e, "Target", target)
    if cmd is not None:
        setp(e, "Command", cmd)
    if lck is not None:
        setp(e, "Lock", lck)
    if confirm:
        setp(e, "Confirm", text(confirm))
    if revealed_by:
        setp(e, "RevealedByKnowledge", tag(revealed_by))
    return e


def ending_choices(label, place):
    """The choices of the end of the game from this place (endings.py), or nothing without the Endings plugins."""
    if not hasattr(unreal, "EndingScriptAsset") or not hasattr(unreal, "TerminalEndingHandler"):
        return None
    cmd = unreal.TerminalCommand()
    setp(cmd, "Command", tag("Terminal.Command.Ending.Choices"))
    setp(cmd, "Link", place)
    return entry(label, "LIST", cmd=cmd)


def make_entry(label, k, target, revealed):
    if k == "ENDING":
        return ending_choices(label, target)
    return entry(label, k, target=target, revealed_by=revealed)


def page(pid, title, body, entries, lck=None, back=True):
    p = unreal.TerminalPage()
    setp(p, "Id", pid)
    setp(p, "Title", text(title))
    setp(p, "Body", text(body))
    setp(p, "Entries", entries)
    if lck is not None:
        setp(p, "Lock", lck)
    setp(p, "bAddBackEntry", back)
    return p


def document(did, title, sender, date, body, teaches=(), lck=None):
    d = unreal.TerminalDocument()
    setp(d, "Id", did)
    setp(d, "Title", text(title))
    setp(d, "From", text(sender))
    setp(d, "Date", text(date))
    setp(d, "Body", text(body))
    if teaches:
        setp(d, "Teaches", tags(*teaches))
    if lck is not None:
        setp(d, "Lock", lck)
    return d


# --------------------------------------------------------------------------------------------
# The archive
# --------------------------------------------------------------------------------------------
def make_fragment(row):
    f = unreal.StoryFragment()
    setp(f, "Id", row["id"])
    setp(f, "Kind", getattr(unreal.StoryFragmentKind, row["kind"].upper()))
    setp(f, "Title", text(row["title"]))
    setp(f, "Author", text(row["author"]))
    setp(f, "Date", text(table.day_label(row)))
    setp(f, "Order", table.order(row))
    setp(f, "Body", text(row["body"]))
    if row["threads"]:
        setp(f, "Threads", tags(*["Story.Thread." + t for t in row["threads"]]))
    setp(f, "Lead", text(row.get("lead", "")))
    setp(f, "PointsTo", list(row.get("points", [])))
    setp(f, "Zone", tag(row["zone"]))
    if row.get("teaches"):
        setp(f, "Teaches", tags(*row["teaches"]))
    if row.get("when"):
        event, carried = row["when"]
        setp(f, "TriggerEvent", tag(event))
        setp(f, "TriggerTags", tags(*carried))
        setp(f, "PresentationDelay", row.get("delay", 1.5))
    lines = []
    for speaker, words in row.get("spoken", []):
        line = unreal.StorySpokenLine()
        if speaker:
            setp(line, "Speaker", speaker)
        setp(line, "Text", text(words))
        lines.append(line)
    setp(f, "Spoken", lines)
    return f


def make_thread(row):
    t = unreal.StoryThread()
    setp(t, "Tag", tag("Story.Thread." + row["id"]))
    setp(t, "Title", text(row["title"]))
    setp(t, "Question", text(row["question"]))
    setp(t, "Needed", row["needed"])
    setp(t, "Must", list(row["must"]))
    setp(t, "Conclusion", text(row["conclusion"]))
    if row.get("teaches"):
        setp(t, "Teaches", tags(*row["teaches"]))
    return t


def build_archive():
    asset = make_asset(STORY_DIR, "DA_Story_Ship", unreal.StoryArchiveAsset)
    if not asset:
        return
    setp(asset, "Threads", [make_thread(row) for row in table.THREADS])
    setp(asset, "Fragments", [make_fragment(row) for row in table.FRAGMENTS])
    save(asset)
    log("  + DA_Story_Ship: %d fragments, %d questions" % (len(table.FRAGMENTS), len(table.THREADS)))


# --------------------------------------------------------------------------------------------
# The terminals
# --------------------------------------------------------------------------------------------
def build_terminal(row):
    plain = terminals.plain
    asset = make_asset(TERMINAL_DIR, "DA_Terminal_" + row["id"], unreal.TerminalDefinition)
    if not asset:
        return
    setp(asset, "SystemName", text(plain(row["system"])))
    setp(asset, "BootLines", [text(plain(line.format(station=row["station"]))) for line in terminals.BOOT])
    setp(asset, "StartPage", row["pages"][0][0])
    pages = []
    for number, (pid, title, body, code, entries) in enumerate(row["pages"]):
        lck = None
        if code:
            lck = lock(code=code["code"], knowledge=code["knowledge"], hint=plain(code["hint"]), lock_id=code["lock_id"])
        pages.append(page(pid, plain(title), plain(body),
                          [e for e in (make_entry(plain(label), k, target, revealed) for label, k, target, revealed in entries) if e],
                          lck=lck, back=number > 0))
    setp(asset, "Pages", pages)
    setp(asset, "Documents", [document(did, title, sender, date, body, teaches=teaches)
                              for did, title, sender, date, body, teaches in terminals.documents_of(row["id"])])
    setp(asset, "bRequireLogin", False)
    save(asset)
    log("  + DA_Terminal_%s" % row["id"])


def main():
    steps = [("archive", build_archive)] + [(row["id"], lambda row=row: build_terminal(row)) for row in terminals.TERMINALS]
    for name, step in steps:
        try:
            step()
        except Exception as exc:  # keep going: every step is independent
            fail("%s failed: %s" % (name, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[story] ! " + f)


main()
