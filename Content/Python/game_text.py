"""Texts the player sees, for the content scripts: text("Fouiller la caisse").

The words stay in French in the scripts. The asset receives a link to the "Game" text table
(Content/Texts/Game.csv, see UGameTextSettings::Tables), whose translations are in Content/Texts/<culture>.
After adding or changing a text: python3 Tools/Localization/update_texts.py, then translate the new lines.
See Docs/Localisation/README.md.
"""
import csv
import hashlib
import os

import unreal

TABLE = "Game"
_known, _read_at = set(), None


def key_of(words, context=""):
    """The key follows the words: a changed sentence is a new text, so an old translation never sticks to it.
    context: only when the same French words need two translations."""
    return hashlib.sha1((context + "|" + words if context else words).encode("utf-8")).hexdigest()[:12]


def table_file():
    return os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Texts", TABLE + ".csv")


def _load():
    global _known, _read_at
    stamp = os.path.getmtime(table_file()) if os.path.exists(table_file()) else None
    if stamp != _read_at:               # the editor keeps modules between two runs
        _read_at = stamp
        with open(table_file(), encoding="utf-8", newline="") as f:
            _known = {row["Key"] for row in csv.DictReader(f)}
    return _known


def text(words, context=""):
    """The words as a translatable text. Not in the table yet: a plain text, French in every language."""
    words = str(words)
    if not words.strip():
        return unreal.Text(words)
    key = key_of(words, context)
    if key not in _load():
        unreal.log_warning("[Texts] Not in Content/Texts/%s.csv, will stay in French: %s" % (TABLE, words[:80]))
        return unreal.Text(words)
    return unreal.LOCTABLE(TABLE, key)
