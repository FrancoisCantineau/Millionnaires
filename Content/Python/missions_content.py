"""Unreal console: py missions_content.py [--dry] [--overwrite]

Creates the content of the first playable loop (no level is touched):
  /Game/30-Game_Settings/Data/Missions/DA_Mission_SubstationB      control room -> repair the relay -> back
  /Game/30-Game_Settings/Data/Missions/DA_Mission_Test             short version for the Mission bay of L_TestGallery
  /Game/30-Game_Settings/Data/Terminals/DA_Terminal_ControlRoom    dashboard: missions, crew, stores, ship state

What to place by hand in the level: Docs/BoucleJouable/README.md.
Run it after onboarding_setup.py (the radio voices) and dispatch_content.py (the crew and its missions).

Existing assets are left alone unless --overwrite. Output Log, LogPython, prefix [missions].
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

MISSION_DIR = "/Game/30-Game_Settings/Data/Missions"
TERMINAL_DIR = "/Game/30-Game_Settings/Data/Terminals"

report = []
failures = []


def log(msg):
    unreal.log("[missions] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[missions] ! " + msg)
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


def command(cmd, link=None):
    c = unreal.TerminalCommand()
    setp(c, "Command", tag(cmd))
    if link:
        setp(c, "Link", link)
    return c


def entry(label, k, target=None, cmd=None):
    e = unreal.TerminalEntry()
    setp(e, "Label", text(label))
    setp(e, "Kind", kind(k))
    if target:
        setp(e, "Target", target)
    if cmd is not None:
        setp(e, "Command", cmd)
    return e


def page(pid, title, body, entries, back=True):
    p = unreal.TerminalPage()
    setp(p, "Id", pid)
    setp(p, "Title", text(title))
    setp(p, "Body", text(body))
    setp(p, "Entries", entries)
    setp(p, "bAddBackEntry", back)
    return p


# --------------------------------------------------------------------------------------------
# Missions
# --------------------------------------------------------------------------------------------
def cue(trigger, speaker=None, line="", at=None, pressure=False, cut=None, restore=None):
    """trigger = python name of EMissionCueTrigger (AT_ELAPSED...). at = seconds since the problem appeared."""
    c = unreal.MissionCue()
    setp(c, "Trigger", getattr(unreal.MissionCueTrigger, trigger))
    if at is not None:
        setp(c, "ElapsedSeconds", float(at))
    setp(c, "bRaisesPressure", pressure)
    if speaker:
        setp(c, "SpeakerId", speaker)
    if line:
        setp(c, "Subtitle", text(line))
    if cut:
        setp(c, "PowerCutZone", tag(cut))
    if restore:
        setp(c, "PowerRestoreZone", tag(restore))
    return c


def build_mission(name, mission_tag, title, briefing, start, back, objective, objective_text, zone, money, cues):
    asset = make_asset(MISSION_DIR, name, unreal.MissionDefinition)
    if not asset:
        return
    setp(asset, "MissionTag", tag(mission_tag))
    setp(asset, "Title", text(title))
    setp(asset, "Briefing", text(briefing))
    setp(asset, "StartAreaTag", tag(start))
    setp(asset, "ReturnAreaTag", tag(back))
    setp(asset, "ObjectiveTags", tags(objective))
    label = unreal.MissionObjectiveText()
    setp(label, "ObjectiveTag", tag(objective))
    setp(label, "Description", text(objective_text))
    setp(asset, "ObjectiveTexts", [label])
    setp(asset, "LinkedIncidentTag", tag("Incident.Power"))
    setp(asset, "LinkedZone", tag(zone))
    # A short circuit is an Incident.Power too, but the lights are still on: no mission before the current goes.
    setp(asset, "LinkedSystem", tag("Incident.AffectsSystem.Power"))
    reward = unreal.MissionReward()
    setp(reward, "Money", money)
    setp(asset, "Reward", reward)
    setp(asset, "Cues", cues)
    save(asset)
    log("  + " + name)


def build_substation_b():
    # The way there gets darker the longer it takes; the repair gives everything back.
    corridor = "Zone.Quarter.Tech"
    build_mission(
        "DA_Mission_SubstationB", "Mission.SubstationB", "Sous-station B",
        "Le relais de la sous-station B a sauté. Le pont technique est dans le noir et l'air n'y circule plus. "
        "Il faut le réarmer à la main, puis revenir.",
        "Area.ControlRoom", "Area.ControlRoom",
        "Objective.SubstationB.Relay", "Réarmer le relais de la sous-station B",
        "Zone.Technical.Substation", 150, [
            cue("ON_LEFT_START_AREA", "Mara", "Je vous suis au micro. Lampe basse, pas de course. Ce qui vit là-dessous écoute mieux que nous."),
            cue("AT_ELAPSED", "Meridian", "Le pont technique n'est plus ventilé depuis trois minutes.", at=180, pressure=True),
            cue("AT_ELAPSED", "Mara", "La coursive technique vient de lâcher aussi. Vous allez marcher dans le noir.", at=360, pressure=True, cut=corridor),
            cue("AT_ELAPSED", "Meridian", "Neuf minutes. Je détecte du mouvement entre vous et la salle de commandes.", at=540, pressure=True),
            cue("ON_RETURNING", "Mara", "Le courant revient ! Rentrez. Et ne traînez pas : ce relais a fait du bruit.", restore=corridor),
            cue("ON_SUCCEEDED", "Meridian", "Sous-station B stable. Vous avez gagné du temps. Pas du repos."),
        ])


def build_test_mission():
    zone = "Zone.Test.Mission"
    build_mission(
        "DA_Mission_Test", "Mission.Test", "Relais de test",
        "Couper le courant de la baie fait apparaître cette mission. Réparer le relais, puis aller dans la zone de retour.",
        "Area.Test.Start", "Area.Test.Return",
        "Objective.Test.Relay", "Réparer le relais de la baie",
        zone, 50, [
            cue("ON_LEFT_START_AREA", "Mara", "Test : vous êtes sorti de la zone de départ."),
            cue("AT_ELAPSED", "Meridian", "Test : une minute depuis la panne, la pression monte.", at=60, pressure=True),
            cue("ON_RETURNING", "Mara", "Test : relais réparé, il faut revenir."),
            cue("ON_SUCCEEDED", "Meridian", "Test : mission réussie, prime versée."),
        ])


# --------------------------------------------------------------------------------------------
# Control room terminal
# --------------------------------------------------------------------------------------------
def build_control_room():
    asset = make_asset(TERMINAL_DIR, "DA_Terminal_ControlRoom", unreal.TerminalDefinition)
    if not asset:
        return
    setp(asset, "SystemName", text("MERIDIAN OS 4.1 - SALLE DE COMMANDES"))
    setp(asset, "BootLines", [
        text("MERIDIAN BIOS V2.03 (C) ORION CRUISE LINES"),
        text("ALIMENTATION DE SECOURS . OK"),
        text("LIAISON AVEC LES PONTS .. PARTIELLE"),
    ])
    setp(asset, "StartPage", "main")
    setp(asset, "Pages", [
        page("main", "TABLEAU DE BORD", "Y aller soi-même, ou envoyer l'équipage. Rien n'attend.", [
            entry("", "LIST", cmd=command("Terminal.Command.Dispatch.News", link="reports")),
            entry("Aucun problème pour l'instant", "LIST", cmd=command("Terminal.Command.Mission.List")),
            entry("", "LIST", cmd=command("Terminal.Command.Dispatch.Urgent")),
            entry("", "LIST", cmd=command("Terminal.Command.Food.Alert", link="food")),
            entry("État du vaisseau", "COMMAND", cmd=command("Terminal.Command.Ship.Incidents")),
            entry("Équipage et expéditions", "PAGE", target="crew"),
            entry("Vivres et serres", "PAGE", target="food"),
            entry("Raccourcis", "PAGE", target="shortcuts"),
            entry("Dossier de bord", "PAGE", target="story"),
            entry("Consignes", "PAGE", target="guide"),
            entry("Quitter", "EXIT"),
        ], back=False),
        page("crew", "ÉQUIPAGE ET EXPÉDITIONS", "Ceux qui partent ne reviennent pas toujours.", [
            entry("Envoyer une équipe", "PAGE", target="offers"),
            entry("Équipes dehors", "PAGE", target="teams"),
            entry("Comptes rendus", "PAGE", target="reports"),
            entry("Chercher une ressource", "PAGE", target="request"),
            entry("Déposer ce que je porte", "PAGE", target="deposit"),
            entry("Armurerie", "PAGE", target="armory"),
            entry("État de l'équipage", "COMMAND", cmd=command("Terminal.Command.Dispatch.Crew")),
            entry("Réserves", "COMMAND", cmd=command("Terminal.Command.Dispatch.Stores")),
        ]),
        page("food", "VIVRES ET SERRES", "Ce qu'il reste, ce qui pousse, et ce que chacun reçoit.", [
            entry("État des vivres", "COMMAND", cmd=command("Terminal.Command.Food.Status")),
            entry("Décider des rations", "PAGE", target="rations"),
            entry("Aucune serre à bord", "LIST", cmd=command("Terminal.Command.Farm.List")),
            entry("Choisir la prochaine culture", "PAGE", target="crops"),
        ]),
        page("rations", "RATIONS", "Moins manger, c'est tenir plus longtemps. La faim use le moral et les gestes.", [
            entry("Aucune consigne possible", "LIST", cmd=command("Terminal.Command.Food.Rations")),
        ]),
        page("crops", "PROCHAINE CULTURE", "Plantée dans les bacs qui se libèrent. Rien n'est arraché.", [
            entry("Aucune semence", "LIST", cmd=command("Terminal.Command.Farm.Crops")),
        ]),
        page("shortcuts", "RACCOURCIS", "Ce qui est ouvert le reste. Le vaisseau en cache d'autres.", [
            entry("Aucun passage repéré", "LIST", cmd=command("Terminal.Command.Shortcut.List")),
        ]),
        page("story", "DOSSIER DE BORD", "Ce que nous savons de ce qui s'est passé ici. Le reste est encore dans les couloirs.", [
            entry("Rien au dossier pour l'instant", "LIST", cmd=command("Terminal.Command.Story.Threads")),
            entry("Chronologie", "PAGE", target="timeline"),
        ]),
        page("guide", "CONSIGNES", "Ce que MERIDIAN vous a dit, pour ne pas avoir à le redemander.", [
            entry("Rien à retenir pour l'instant", "LIST", cmd=command("Terminal.Command.Guide.List")),
        ]),
        page("timeline", "CHRONOLOGIE", "Tout ce qui a été trouvé, dans l'ordre où c'est arrivé.", [
            entry("Rien au dossier pour l'instant", "LIST", cmd=command("Terminal.Command.Story.Timeline")),
        ]),
        page("offers", "ENVOYER UNE ÉQUIPE", "Ouvrir une fiche pour choisir qui part, et avec quoi.", [
            entry("Aucune expédition proposée", "LIST", cmd=command("Terminal.Command.Dispatch.Offers")),
        ]),
        page("teams", "ÉQUIPES DEHORS", "Choisir une équipe pour la rappeler.", [
            entry("Tout le monde est à bord", "LIST", cmd=command("Terminal.Command.Dispatch.Teams")),
        ]),
        page("reports", "COMPTES RENDUS", "Ce qu'ils ont ramené, et dans quel état.", [
            entry("Personne n'est encore rentré", "LIST", cmd=command("Terminal.Command.Dispatch.Reports")),
        ]),
        page("deposit", "DÉPOSER CE QUE JE PORTE", "Les vivres nourrissent l'équipage. Les armes partent avec lui.", [
            entry("Rien d'utile dans vos poches", "LIST", cmd=command("Terminal.Command.Dispatch.Deposit")),
        ]),
        page("armory", "ARMURERIE", "Ce que vous pouvez reprendre. Une arme ici est une arme en moins pour eux.", [
            entry("Rien pour vous", "LIST", cmd=command("Terminal.Command.Dispatch.Take")),
        ]),
        page("request", "CHERCHER UNE RESSOURCE", "Ajoute une expédition au tableau. S'il n'en reste plus près d'ici, il faudra aller plus loin.", [
            entry("Aucune réserve connue", "LIST", cmd=command("Terminal.Command.Dispatch.Request")),
        ]),
    ])
    save(asset)
    log("  + DA_Terminal_ControlRoom")


def main():
    for step in (build_substation_b, build_test_mission, build_control_room):
        try:
            step()
        except Exception as exc:  # keep going: every step is independent
            fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[missions] ! " + f)


main()
