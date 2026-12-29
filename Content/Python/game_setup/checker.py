"""Runs the rules on the open level, prints and writes the result. See check_level.py."""
import os
import time
import traceback

import unreal

from . import rules, runner
from .level import Level

PREFIX = "[niveau] "
LACKS, WRONG, ADVICE, ABSENT, OK = "MANQUE", "À CORRIGER", "CONSEIL", "PAS POSÉ", "OK"


class Entry(object):
    def __init__(self, step, kind, what, gesture="", actor=None):
        self.step, self.kind, self.what, self.gesture, self.actor = step, kind, what, gesture, actor
        self.number = 0

    def line(self):
        head = "%s%s" % ("%d. " % self.number if self.number else "", self.kind)
        name = "%s : " % self.actor.get_actor_label() if self.actor is not None and self.kind == WRONG else ""
        return "%s  %s%s%s" % (head, name, self.what, "\n      -> " + self.gesture if self.gesture else "")


class Book(object):
    """Where the rules write. wrong() returns False so that a rule can keep track in one line."""

    def __init__(self):
        self.step, self.entries = 0, []

    def add(self, *args):
        self.entries.append(Entry(self.step, *args))

    def lacks(self, what, gesture):
        self.add(LACKS, what, gesture)

    def wrong(self, actor, what, gesture):
        self.add(WRONG, what, gesture, actor)
        return False

    def advice(self, what, gesture, actor=None):
        self.add(ADVICE, what, gesture, actor)

    def absent(self, what, gesture):
        self.add(ABSENT, what, gesture)

    def ok(self, what):
        self.add(OK, what)


def check(level):
    book = Book()
    for number, title, steps in rules.STEPS:
        book.step = number
        for rule in steps:
            try:
                rule(level, book)
            except Exception as exc:        # one rule that breaks must not hide the others
                last = traceback.extract_tb(exc.__traceback__)[-1]
                book.advice("Vérification « %s » arrêtée (%s, %s ligne %d)" % (rule.__name__, exc, os.path.basename(last.filename), last.lineno),
                            "Vérifier cette partie à la main, et donner cette ligne à Claude")
    count = 0
    for entry in book.entries:
        if entry.kind in (LACKS, WRONG):
            count += 1
            entry.number = count
    return book.entries


def shown(entry, steps, everything):
    if everything:
        return True
    if steps:
        return entry.step in steps and entry.kind != OK
    return entry.kind in (LACKS, WRONG) or entry.step == 1 and entry.kind == ADVICE


def verdict(entries):
    """(ready, sentence)"""
    first = [e for e in entries if e.step == 1]
    if any(e.kind in (LACKS, WRONG) for e in first):
        return False, "La boucle n'est pas encore jouable : %d point(s) à régler à l'étape 1." % sum(e.kind in (LACKS, WRONG) for e in first)
    later = sum(e.kind == WRONG for e in entries)
    return True, "Tout ce qu'il faut pour la première boucle est posé." + (" Reste %d réglage(s) à corriger plus loin." % later if later else "")


def report(level, entries, steps=(), everything=False):
    lines = ["Vérification de %s, %s" % (level.name, time.strftime("%d/%m/%Y %H:%M"))]
    if level.missing_classes:
        lines.append("Classes absentes (plugin désactivé ou pas compilé), non vérifiées : %s" % ", ".join(level.missing_classes))
    full = list(lines)
    for number, title, _ in rules.STEPS:
        mine = [e for e in entries if e.step == number]
        done, absent = sum(e.kind == OK for e in mine), sum(e.kind == ABSENT for e in mine)
        head = "Étape %d, %s : %d en place, %d pas encore posé(s)" % (number, title, done, absent)
        full += ["", head] + ["  " + e.line() for e in mine]
        if not steps or number in steps:
            lines += ["", head] + ["  " + e.line() for e in mine if shown(e, steps, everything)]
    ready, sentence = verdict(entries)
    path = os.path.join(runner.report_folder(), "niveau.txt")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(full + ["", sentence]) + "\n")
    for line in lines:
        for part in line.split("\n"):
            (unreal.log_warning if any(k in part for k in (LACKS, WRONG)) else unreal.log)(PREFIX + part)
    (unreal.log if ready else unreal.log_warning)(PREFIX + sentence)
    unreal.log(PREFIX + "Rapport complet : %s. Une étape en détail : py check_level.py --step 4" % path)
    return sentence, path


def run(steps=(), everything=False, select=None, fix_streaming=False):
    """select: numbers of the points whose actors to select, [] for all of them, None for none."""
    if runner.playing():
        unreal.log_warning(PREFIX + "! Le jeu tourne : arrêter le Play, puis relancer.")
        return None
    level = Level()
    if fix_streaming:
        changed = rules.stay_loaded(level)
        unreal.log(PREFIX + ("Gardés chargés : %s. Ctrl+Z pour annuler, sinon sauver le niveau." % ", ".join(changed) if changed
                             else "Rien à garder chargé."))
    entries = check(level)
    result = report(level, entries, steps, everything)
    if select is not None:
        actors = []
        for entry in entries:
            if entry.actor is not None and entry.number and (not select or entry.number in select) and entry.actor not in actors:
                actors.append(entry.actor)
        unreal.get_editor_subsystem(unreal.EditorActorSubsystem).set_selected_level_actors(actors)
        unreal.log(PREFIX + "%d acteur(s) sélectionné(s). Touche F dans la vue pour y aller." % len(actors))
    return entries, result
