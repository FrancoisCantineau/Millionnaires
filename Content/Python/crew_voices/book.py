"""Reads the lines_*.py files into entries. No Unreal here.

LINES = { "Situation" or "Situation @Tag @Tag": [entry, ...] }
entry = "Speaker: text"                      one line
        "Speaker: text | Speaker: text"      a short exchange
        ("options", "Speaker: text | ...")   with conditions

Speaker: a character id, * (anyone in the control room), Listener (the one the player controls, never the
Officer), Subject (the one it is about).
Options, separated by spaces:
  calm, tense, steady, break   stress of the one who opens (table.MOODS)
  to=officer / to=crew         who the player is now: "vous" for the Officer, "tu" for the others
  me=Ilya                      the player controls Ilya
  about=Sofia                  it is about Sofia
  from=2                       from the second time on
  once                         once per game
  w=2                          twice as likely
  aside                        they talk to each other, not to the player (only for the checker)
"""
import importlib
import zlib

from crew_voices import table

FILES = ("lines_missions", "lines_crew", "lines_ship", "lines_dispatch")
SPECIAL = {"*": None, "Listener": "Listener", "Subject": "Subject"}


class BookError(Exception):
    pass


def parse_entry(key, raw):
    situation, *about = key.split(" @")
    options, body = raw if isinstance(raw, tuple) else ("", raw)
    entry = {"situation": situation, "about": about, "subject": None, "listener": "Anyone", "me": None, "stress": (0.0, 1.0),
             "from": 1, "once": False, "aside": False, "weight": 1.0, "lines": []}
    for option in options.split():
        name, _, value = option.partition("=")
        if option in table.MOODS:
            entry["stress"] = table.MOODS[option]
        elif name == "to" and value in ("officer", "crew"):
            entry["listener"] = "Starter" if value == "officer" else "Crew"
        elif name == "me" and value:
            entry["me"] = value
        elif name == "about" and value:
            entry["subject"] = value
        elif name == "from" and value.isdigit():
            entry["from"] = int(value)
        elif option in ("once", "aside"):
            entry[option] = True
        elif name == "w" and value:
            entry["weight"] = float(value)
        else:
            raise BookError("%s: unknown option %r" % (key, option))
    ids = {c[0] for c in table.CHARACTERS}
    for part in body.split(" | "):
        speaker, colon, text = part.partition(": ")
        if not colon or (speaker not in ids and speaker not in SPECIAL):
            raise BookError("%s: no known speaker in %r" % (key, part))
        entry["lines"].append((SPECIAL.get(speaker, speaker), text.strip()))
    # From the words and the conditions: stable as long as nobody rewrites the line.
    entry["id"] = "%s.%08x" % (situation, zlib.crc32((key + "/" + options + "/" + body).encode("utf-8")))
    return entry


def entries():
    result = []
    for name in FILES:
        module = importlib.import_module("crew_voices." + name)
        for key, raws in module.LINES.items():
            result += [parse_entry(key, raw) for raw in raws]
    return result


def voice_of(entry, index):
    """Who records a line, or None: said by whoever is there, or with a {word} in it. One sound cannot fit, it stays a subtitle."""
    speaker, text = entry["lines"][index]
    if speaker == "Listener":
        speaker = entry["me"]
    elif speaker == "Subject":
        speaker = entry["subject"]
    return None if "{" in text else speaker


def voice_name(entry, index):
    """Asset name of the recorded voice of one line."""
    return "VO_%s_%d" % (entry["id"].replace(".", "_"), index + 1)
