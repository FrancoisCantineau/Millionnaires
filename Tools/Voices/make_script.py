#!/usr/bin/env python3
"""The recording script of the crew: one file per character, every line with its asset name, its moment and its mood.

Usage: python3 Tools/Voices/make_script.py [output directory, Docs/Voix/Textes by default]

Source: Content/Python/crew_voices. The files are rewritten each time: change the lines there, not here.
"""
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'Content', 'Python'))
from crew_voices import book, table  # noqa: E402

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'Docs', 'Voix', 'Textes')

MOMENTS = {
    "Mission.Departure": "Le joueur part en mission", "Mission.Objective": "Une étape est faite", "Mission.Pressure": "Le temps presse",
    "Mission.Returning": "Réparé, il faut rentrer", "Mission.Succeeded": "Mission réussie", "Mission.Failed": "Mission ratée",
    "Campaign.Lost": "Une réparation est perdue pour de bon", "Campaign.Relapsed": "Un bricolage lâche",
    "Repair.Makeshift": "Réparé avec les moyens du bord", "Repair.Slipped": "Le geste de réparation a glissé",
    "Agent.Dead": "Un membre de l'équipage est mort", "Agent.Missing": "Quelqu'un a disparu", "Agent.Found": "Un disparu est retrouvé",
    "Agent.Taken": "Trop d'appels restés sans réponse", "Agent.Recruited": "Quelqu'un rejoint l'équipage", "Team.Failed": "Une équipe rentre bredouille",
    "Team.Back": "Une équipe est rentrée", "Supply.Low": "Les réserves baissent", "Supply.Out": "Une réserve est vide", "Intercom.Missed": "Un appel manqué",
    "Relay.Takeover": "Quelqu'un prend la relève", "Body.Found": "La lampe tombe sur le corps", "Body.Carried": "Le corps est porté",
    "Body.Saved": "Le blessé est à l'infirmerie", "Player.WokeUp": "Réveil à l'infirmerie", "Shortcut.Spotted": "Un raccourci est repéré",
    "Shortcut.Open": "Un raccourci est ouvert", "Shortcut.WrongSide": "Barré de l'autre côté", "Threat.Seen": "Une créature en vue",
    "Threat.Lure": "Une créature imite un bruit", "Threat.Frozen": "Une créature figée par la lampe", "Threat.Lost": "La créature a perdu la trace",
    "Threat.Wounded": "Créature blessée", "Threat.Killed": "Créature tuée", "Nest.Discovered": "Un nid", "Nest.Destroyed": "Nid détruit",
    "Growth.Heart": "Un cœur organique est détruit", "Growth.Breach": "Une cloison rongée", "Apex.Stirring": "La lumière rôde, loin",
    "Apex.Near": "La lumière approche", "Apex.Manifested": "La lumière est là", "Apex.Touched": "La lumière a touché le joueur",
    "Apex.Drank": "La lumière boit une lampe", "Apex.Left": "La lumière est partie", "Flashlight.Low": "La lampe faiblit", "Weapon.Broken": "L'arme casse",
    "Farm.Started": "La serre repart", "Farm.Trouble": "La serre va mal", "Farm.Ripe": "Une récolte est prête",
    "Cold.Lost": "La chambre froide s'arrête", "Rations.Changed": "Les rations changent", "Crew.Hungry": "L'équipage a faim",
    "Crew.Starving": "L'équipage est affamé", "Crew.Fed": "Tout le monde mange de nouveau", "Stomach.Growl": "Le ventre du joueur gronde",
    "Story.Found": "Un fragment de l'histoire rejoint le dossier", "Story.Deduced": "Le joueur a recoupé les pièces d'une question",
    "Idle": "Un long silence à la radio",
    "Dispatch.Departure": "En équipe : départ", "Dispatch.Arrival": "En équipe : arrivée", "Dispatch.WorkSuccess": "En équipe : réussite",
    "Dispatch.WorkPartial": "En équipe : réussite partielle", "Dispatch.WorkFailure": "En équipe : échec", "Dispatch.ZoneEmpty": "En équipe : zone vidée",
    "Dispatch.BackInShip": "En équipe : retour", "Dispatch.AgentLost": "En équipe : quelqu'un ne répond plus", "Dispatch.Recalled": "En équipe : rappel",
    "Dispatch.Refusal": "Refuse de partir", "Dispatch.AgentInjured": "En équipe : blessure", "Dispatch.GearBroken": "En équipe : matériel cassé",
    "Dispatch.Panic": "En équipe : panique", "Dispatch.Fled": "En équipe : quelqu'un s'enfuit", "Dispatch.Resting": "Va se reposer",
}
WHO = {None: "n'importe qui", "Listener": "celui que le joueur contrôle", "Subject": "celui dont on parle"}
MOODS = {"calm": "calme", "tense": "tendu", "steady": "solide", "break": "à bout"}


def mood(entry):
    return next((MOODS[name] for name, span in table.MOODS.items() if span == entry["stress"]), "")


def cell(text):
    return text.replace("|", "\\|")


def rows_for(speaker):
    """Lines a character records, or (None) the ones that stay subtitles."""
    for entry in book.entries():
        for index, (who, text) in enumerate(entry["lines"]):
            if book.voice_of(entry, index) == speaker:
                notes = [mood(entry)] + ["%s" % a for a in entry["about"]]
                if entry["subject"]:
                    notes.append("à propos de " + entry["subject"])
                if len(entry["lines"]) > 1:
                    other = entry["lines"][index - 1][1] if index else entry["lines"][1][1]
                    notes.append(("après « %s »" if index else "avant « %s »") % other)
                yield entry["situation"], book.voice_name(entry, index) if speaker else WHO.get(who, who), ", ".join(n for n in notes if n), text


def write(name, title, intro, speaker):
    rows = list(rows_for(speaker))
    if not rows:
        return 0
    out = ["# " + title, "", intro, "", "%d répliques. Fichier fabriqué par `python3 Tools/Voices/make_script.py`, ne pas le modifier à la main." % len(rows)]
    current = None
    for situation, voice, notes, text in sorted(rows, key=lambda r: list(MOMENTS).index(r[0])):
        if situation != current:
            current = situation
            out += ["", "## " + MOMENTS[situation], "", "| Réplique | Jeu | %s |" % ("Fichier" if speaker else "Qui parle"), "| --- | --- | --- |"]
        out.append("| %s | %s | %s |" % (cell(text), cell(notes), "`%s`" % voice if speaker else voice))
    with open(os.path.join(OUT, name + ".md"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out) + "\n")
    return len(rows)


def main():
    missing = {e["situation"] for e in book.entries()} - set(MOMENTS)
    if missing:
        sys.exit("MOMENTS has no name for: " + ", ".join(sorted(missing)))
    os.makedirs(OUT, exist_ok=True)
    for char_id, short, _always, _color, direction in table.CHARACTERS:
        count = write(char_id, short[0].upper() + short[1:], direction, char_id)
        print("%-10s %d" % (char_id, count))
    count = write("Sous-titres-seuls", "Répliques à garder en sous-titres", "Dites par n'importe qui, ou avec un nom, un lieu ou un nombre qui change "
                  "({Subject}, {Zone}...). Un seul enregistrement ne peut pas convenir : elles restent des sous-titres.", None)
    print("%-10s %d" % ("subtitles", count))


if __name__ == "__main__":
    main()
