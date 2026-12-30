"""The first half hour, « Premier quart ». The pitch, once: the lights go, Mara calls, the dashboard shows the
breakdown, the player goes and repairs it, comes back, sends the crew for food, then a second breakdown leaves the
choice. Nothing blocks: every beat gives up after `most` seconds, and a player who goes ahead is never held back.

  lessons   opened when the beat starts            wait   the beat waits until they are learned
  until     or until one of these happens          least / most / then   seconds: at least, at most, pause after
"""
from .words import AWAY, call, cue, event, no, say, when

SCENARIO_ID = "PremierQuart"
TITLE = "Premier quart"


def beat(id, title, start=(), lessons=(), wait=False, until=(), least=0.0, most=0.0, then=0.0, end=()):
    return dict(id=id, title=title, start=list(start), lessons=list(lessons), wait=wait, until=list(until), least=least, most=most,
                then=then, end=list(end))


OUT = event("Event.Mission.LeftStartArea")

BEATS = [
    beat("Reveil", "Réveil", lessons=("Move",), wait=True, least=8, most=40, start=(
        say("Officier ? Ici MERIDIAN. Vous avez perdu connaissance quatre heures. Le vaisseau aussi, d'une certaine façon."),)),

    beat("Noir", "Le noir", lessons=("Flashlight",), wait=True, most=60, then=3, start=(
        cue("CoupureSalleDeCommandes"),)),

    beat("Appel", "Le premier appel", lessons=("Intercom.Answer",), most=90, then=2,
         until=(event("Event.Intercom.Call.Ended"), event("Event.Intercom.Call.Missed"), event("Event.Onboarding.Cue", name="AppelImpossible")),
         start=(call("Mara", "Mara", "Passerelle ? Mara, aux machines. La sous-station B chauffe, elle va lâcher. Il y a quelqu'un là-haut ?", {
             "Intercom.Question.Who": "Ilya et Théo, avec moi. Sofia garde l'infirmerie. On est peu, et on fatigue.",
             "Intercom.Question.Where": "Salle des machines, pont technique. La porte du sas est bloquée, on passe par les gaines.",
             "Intercom.Question.Personal": "Une preuve que c'est moi ? Trois soirs de suite aux cartes, avant l'incident. Vous me devez une bouteille.",
         }, missed_cue="AppelImpossible"),)),

    beat("Tableau", "Le tableau de bord", lessons=("Dashboard",), wait=True, most=120, then=3, start=(
        cue("PremiereMission"),
        say("La sous-station B vient de lâcher. Sans elle, le pont technique s'éteint. Et l'air avec."),)),

    beat("Sortie", "La sous-station B", lessons=("Mission",), most=600,
         until=(OUT, event("Event.Mission.Aborted"), event("Event.Mission.Lost"))),

    # Over as soon as the player is not (or no longer) out: also when nobody left, or the crew did the work.
    beat("Terrain", "Sur le terrain", most=3600, until=(when(no(AWAY), 1.0),)),

    # The crew and MERIDIAN greet the player (Docs/Voix); the tutorial leaves them the floor.
    beat("Retour", "Le retour", least=35, most=60),

    beat("Equipage", "Envoyer l'équipage", lessons=("Dispatch",), most=240, then=5,
         until=(event("Event.Dispatch.Mission.Accepted"), OUT), start=(cue("PremieresOffres"),)),

    # The next breakdown comes by itself (MissionCampaign, three to five minutes after the repair).
    beat("Suite", "Y aller, ou envoyer", most=900,
         until=(event("Event.Onboarding.Lesson.Learned", "Onboarding.Lesson.Choice"), OUT), end=(
             say("Vous connaissez le travail. Ce que je vous ai dit reste au tableau de bord, page Consignes."),)),
]
