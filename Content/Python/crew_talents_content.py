"""Unreal console: py crew_talents_content.py [--dry] [--overwrite]

Creates DA_CrewTalents (no level is touched), Docs/Talents: the job, the talent and the weakness of every crew
member, the injuries, and who gets along with whom. The tables are read by Tools/Balance too: plain values only.
The Dispatch traits of dispatch_content.py stay: they decide the events (panic...), these the numbers.

Run after dispatch_content.py. The asset is left alone if it exists (--overwrite to rebuild it).
Output Log, LogPython, prefix [crew talents].
"""
import re
import sys

import unreal
import game_text

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Crew"
ASSET = "DA_CrewTalents"

# id, name (short: it goes on a terminal line), description (what the player reads: say what it does),
# kind, where it counts (any of these tags; empty = always), chance of the team,
# {Crew.Stat: multiplier}, {Crew.Stat: multiplier for the others of the team}, days (injuries)
# Work, travel, carry, aim, reload, healing: bigger is better. Damage and stress taken: smaller is better.
TALENTS = [
    # Mara
    ("Job.Mechanic", "Mécanicienne", "Répare un tiers plus vite que les autres.", "JOB", [], 0.0,
     {"WorkSpeed": 1.35}, {}, 0.0),
    ("Talent.EngineRooms", "Fille des machines", "Chez elle dans les zones industrielles.", "TALENT", ["Zone.Trait.Industrial"], 0.08,
     {"StressTaken": 0.6}, {}, 0.0),
    ("Fear.Cold", "Doigts gelés", "Dans le froid, ses mains ne suivent plus.", "FEAR", ["Zone.Trait.Cold"], -0.12,
     {"WorkSpeed": 0.75}, {}, 0.0),
    # Ilya
    ("Job.Security", "Agent de sécurité", "Vise mieux, recharge plus vite, encaisse.", "JOB", [], 0.0,
     {"Aim": 1.3, "ReloadSpeed": 1.2, "DamageTaken": 0.9}, {}, 0.0),
    ("Talent.ColdBlood", "Sang-froid", "Garde son calme là où il y a des créatures.", "TALENT", ["Zone.Trait.Infested"], 0.1,
     {"StressTaken": 0.5}, {}, 0.0),
    ("Flaw.OldWound", "Vieille blessure", "Son genou le ralentit et l'empêche de trop porter.", "FLAW", [], 0.0,
     {"TravelSpeed": 0.85, "Carry": 0.9}, {}, 0.0),
    # Sofia
    ("Job.Nurse", "Infirmière", "Ses soins rendent moitié plus. Avec elle, les autres sont moins blessés.", "JOB", [], 0.0,
     {"Healing": 1.5}, {"DamageTaken": 0.85}, 0.0),
    ("Talent.Rescuer", "Ne laisse personne", "Meilleure quand il y a quelqu'un à sauver.", "TALENT", ["Dispatch.Mission.Rescue"], 0.06,
     {}, {}, 0.0),
    ("Fear.Dark", "Peur du noir", "Tremble et s'épuise dans les zones sans lumière.", "FEAR", ["Zone.Trait.Dark"], -0.12,
     {"StressTaken": 1.4, "Aim": 0.8}, {}, 0.0),
    # Théo
    ("Job.KitchenHand", "Commis de cuisine", "Des années à porter des caisses : un tiers de charge en plus.", "JOB", [], 0.0,
     {"Carry": 1.3}, {}, 0.0),
    ("Talent.Stores", "Connaît les réserves", "Sait où chercher quand il faut rapporter quelque chose.", "TALENT", ["Dispatch.Mission.Scavenge"], 0.06,
     {"TravelSpeed": 1.1}, {}, 0.0),
    ("Fear.TightSpaces", "Claustrophobe", "Perd ses moyens dans les endroits exigus ou scellés.", "FEAR", ["Zone.Trait.Cramped", "Zone.Trait.Sealed"], -0.14,
     {"WorkSpeed": 0.75, "StressTaken": 1.5}, {}, 0.0),
    # Nadia
    ("Job.Pilot", "Pilote de navette", "Trouve toujours le chemin le plus court, et vise juste.", "JOB", [], 0.0,
     {"TravelSpeed": 1.25, "Aim": 1.1}, {}, 0.0),
    ("Talent.Electronics", "Électronique de bord", "À l'aise sur les réparations et dans les zones industrielles.", "TALENT",
     ["Dispatch.Mission.Repair", "Zone.Trait.Industrial"], 0.06,
     {"WorkSpeed": 1.15}, {}, 0.0),
    ("Fear.Alone", "Ne supporte plus d'être seule", "Trop de jours sans voir personne. Envoyez quelqu'un avec elle.", "FEAR", ["Crew.Context.Alone"], -0.12,
     {"StressTaken": 1.5}, {}, 0.0),
    # Bram
    ("Job.Steward", "Steward en chef", "Rassure ceux qui partent avec lui.", "JOB", [], 0.0,
     {"Carry": 1.1}, {"StressTaken": 0.85}, 0.0),
    ("Talent.KnowsTheDecks", "Connaît chaque suite", "Passe partout chez les passagers et l'équipage.", "TALENT", ["Zone.Trait.Luxury", "Zone.Trait.Crew"], 0.08,
     {"TravelSpeed": 1.15}, {}, 0.0),
    ("Fear.Creatures", "Froussard", "Dans le noir ou près des créatures, il panique et se fait blesser.", "FEAR", ["Zone.Trait.Infested", "Zone.Trait.Dark"], -0.14,
     {"DamageTaken": 1.15, "StressTaken": 1.4}, {}, 0.0),
    # The Officer
    ("Job.Officer", "Officier de quart", "Rien d'exceptionnel, mais sait tout faire.", "JOB", [], 0.02,
     {"WorkSpeed": 1.05, "Aim": 1.05}, {}, 0.0),
    ("Talent.Leader", "Meneur d'équipe", "Les autres travaillent mieux sous ses ordres.", "TALENT", ["Crew.Context.Team"], 0.04,
     {}, {"WorkSpeed": 1.1}, 0.0),
    ("Flaw.DeskJob", "Des années au bureau", "N'a pas l'habitude de porter.", "FLAW", [], 0.0,
     {"Carry": 0.9}, {}, 0.0),
    # Injuries
    ("Injury.Arm", "Bras abîmé", "Vise mal et porte moins, le temps que ça guérisse.", "INJURY", [], 0.0,
     {"Aim": 0.8, "Carry": 0.75}, {}, 2.0),
    ("Injury.Leg", "Jambe abîmée", "Avance lentement et porte moins, le temps que ça guérisse.", "INJURY", [], 0.0,
     {"TravelSpeed": 0.75, "Carry": 0.9}, {}, 2.0),
    ("Injury.Head", "Commotion", "Travaille lentement, le temps que ça guérisse.", "INJURY", [], 0.0,
     {"WorkSpeed": 0.75, "StressTaken": 1.15}, {}, 1.5),
]

# AgentId of dispatch_content.py, talents (the job first)
MEMBERS = [
    ("Mara", ["Job.Mechanic", "Talent.EngineRooms", "Fear.Cold"]),
    ("Ilya", ["Job.Security", "Talent.ColdBlood", "Flaw.OldWound"]),
    ("Sofia", ["Job.Nurse", "Talent.Rescuer", "Fear.Dark"]),
    ("Theo", ["Job.KitchenHand", "Talent.Stores", "Fear.TightSpaces"]),
    ("Nadia", ["Job.Pilot", "Talent.Electronics", "Fear.Alone"]),
    ("Bram", ["Job.Steward", "Talent.KnowsTheDecks", "Fear.Creatures"]),
    ("Officer", ["Job.Officer", "Talent.Leader", "Flaw.DeskJob"]),
]

# At the start of the game, -1 to 1. Follows what they say to each other (Content/Python/crew_voices).
BONDS = [
    ("Mara", "Theo", 0.5),
    ("Ilya", "Sofia", 0.5),
    ("Nadia", "Bram", 0.4),
    ("Sofia", "Theo", 0.2),
    ("Ilya", "Theo", -0.3),
    ("Mara", "Nadia", -0.3),
]

report = []
failures = []


def log(msg):
    unreal.log("[crew talents] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[crew talents] ! " + msg)
    failures.append(msg)


def pythonize(name):
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    return re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name).lower()


def setp(obj, name, value):
    for candidate in (name, pythonize(name)):
        try:
            obj.set_editor_property(candidate, value)
            return True
        except Exception:
            continue
    fail("cannot set %s.%s" % (type(obj).__name__, name))
    return False


def make_struct(cls, **values):
    value = cls()
    for name, v in values.items():
        setp(value, name, v)
    return value


def tag(name):
    value = unreal.GameplayTag()
    try:
        if value.import_text('(TagName="%s")' % name):
            return value
    except Exception:
        pass
    fail("gameplay tag %s could not be built (is the CrewTalents plugin on?)" % name)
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
    path = "%s/%s" % (DATA_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not OVERWRITE:
            log("%s already exists, kept as is (--overwrite to rebuild)" % name)
            return None
        return None if DRY else unreal.load_asset(path)
    if DRY:
        log("would create %s" % path)
        return None
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DATA_DIR, cls, factory)
    if not asset:
        fail("could not create %s" % path)
    return asset


def build_talent(row):
    ident, name, description, kind, where, chance, effects, on_teammates, days = row
    changes = [make_struct(unreal.CrewStatEffect, Stat=tag("Crew.Stat." + stat), Multiplier=value, bOnTeammates=others)
               for table, others in ((effects, False), (on_teammates, True)) for stat, value in table.items()]
    return make_struct(unreal.CrewTalent, Id=unreal.Name(ident), Name=game_text.text(name), Description=game_text.text(description),
                       Kind=getattr(unreal.CrewTalentKind, kind), Context=tags(where), Chance01=chance, Effects=changes, Days=days)


def main():
    known = {row[0] for row in TALENTS}
    for member, talents in MEMBERS:
        for ident in talents:
            if ident not in known:
                fail("%s has the talent %s, which is not in TALENTS" % (member, ident))
    asset = make_asset(ASSET, unreal.CrewTalentBook)
    if asset:
        setp(asset, "Talents", [build_talent(row) for row in TALENTS])
        setp(asset, "Members", [make_struct(unreal.CrewMemberTalents, MemberId=unreal.Name(member), Talents=[unreal.Name(t) for t in talents])
                                for member, talents in MEMBERS])
        setp(asset, "Bonds", [make_struct(unreal.CrewBond, MemberA=unreal.Name(a), MemberB=unreal.Name(b), Value=value) for a, b, value in BONDS])
        unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
        log("%s: %d talents, %d members, %d bonds" % (ASSET, len(TALENTS), len(MEMBERS), len(BONDS)))
    log("Done: %d problem(s)%s." % (len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[crew talents] ! " + f)


main()
