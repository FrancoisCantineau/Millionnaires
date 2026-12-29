"""Unreal console: py dispatch_content.py [--dry] [--overwrite]

Creates the starting DATA of the Dispatch and of the zone stocks (no level is touched):
  /Game/30-Game_Settings/Data/Zones                ZoneDefinition per place (stocks, traits, danger)
  /Game/30-Game_Settings/Data/Dispatch/Crew        crew profiles (4 at start, 2 to find)
  /Game/30-Game_Settings/Data/Dispatch/Gear        gear the crew can take out
  /Game/30-Game_Settings/Data/Dispatch/Missions    mission definitions with their events
  /Game/30-Game_Settings/Data/Dispatch/DA_DispatchRadio_FR   French radio lines

Config/DefaultGame.ini already points the Dispatch settings at these assets (same names).
Existing assets are left alone unless --overwrite. Every asset is independent: a failure is
reported in the summary (Output Log, LogPython, prefix [dispatch]) and the rest still runs.
Tune numbers in the tables below and run it again with --overwrite.
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

ROOT = "/Game/30-Game_Settings/Data"
ZONE_DIR = ROOT + "/Zones"
CREW_DIR = ROOT + "/Dispatch/Crew"
GEAR_DIR = ROOT + "/Dispatch/Gear"
MISSION_DIR = ROOT + "/Dispatch/Missions"
RADIO_DIR = ROOT + "/Dispatch"

TRAVEL, WORK, RETURN = 1, 2, 4

report = []
failures = []


def log(msg):
    unreal.log("[dispatch] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[dispatch] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# Helpers
# --------------------------------------------------------------------------------------------
def pythonize(name):
    """UE's Python name for a property: bFoo -> foo, successModel -> success_model."""
    if len(name) > 1 and name[0] == "b" and name[1].isupper():
        name = name[1:]
    name = re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name)
    return name.lower()


def setp(obj, name, value):
    """Sets a property by its C++ name (falls back on the Python name)."""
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
    fail("gameplay tag %s could not be built (does it exist in Config/Tags?)" % name)
    return unreal.GameplayTag()


def tags(*names):
    c = unreal.GameplayTagContainer()
    if not names:
        return c
    text = "(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)
    try:
        if c.import_text(text):
            return c
    except Exception:
        pass
    fail("tag container %s could not be built" % (names,))
    return unreal.GameplayTagContainer()


def text(s):
    return game_text.text(s)


def v2(a, b):
    return unreal.Vector2D(a, b)


def ip(a, b):
    return unreal.IntPoint(a, b)


def skill(name):
    return getattr(unreal.DispatchMissionSkill, name.upper())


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


def soft(path):
    """Soft object reference to an asset by package path."""
    obj = unreal.load_asset(path)
    if not obj:
        fail("missing asset %s" % path)
    return obj


def radio(lines):
    result = []
    for line in lines:
        entry = unreal.DispatchRadioLine()
        setp(entry, "Text", text(line))
        result.append(entry)
    return result


# --------------------------------------------------------------------------------------------
# 1. Zones
# --------------------------------------------------------------------------------------------
# tag, name, description, traits, travel cost, danger, known at start, [(resource, initial, max, regen/day)]
ZONES = [
    ("Zone.Food.Kitchen", "Cuisines du restaurant", "Les cuisines de service, derrière le restaurant. Encore des vivres.",
     ["Zone.Trait.Crew"], 4, 0.25, True,
     [("Resource.Food.Fresh", 10, 10, 0), ("Resource.Food.Preserved", 8, 8, 0), ("Resource.Tools", 2, 2, 0), ("Resource.Medical", 1, 1, 0)]),
    ("Zone.Food.ColdStorage", "Chambre froide", "Glaciale et sans lumière depuis la coupure. Le plus gros stock de frais.",
     ["Zone.Trait.Cold", "Zone.Trait.Dark"], 5, 0.35, True,
     [("Resource.Food.Fresh", 18, 18, 0), ("Resource.Food.Preserved", 6, 6, 0)]),
    ("Zone.Food.Storeroom", "Réserve du pont équipage", "Étagères de conserves et caisses de pièces.",
     ["Zone.Trait.Crew", "Zone.Trait.Cramped"], 3, 0.15, True,
     [("Resource.Food.Preserved", 12, 12, 0), ("Resource.Parts", 4, 4, 0), ("Resource.Tools", 2, 2, 0), ("Resource.Power", 2, 2, 0)]),
    ("Zone.Food.Hydroponics", "Serres hydroponiques", "Les cultures repoussent tant que l'eau circule. De quoi nourrir tout le monde, si on les garde.",
     ["Zone.Trait.Industrial"], 8, 0.3, False,
     [("Resource.Food.Fresh", 8, 20, 5), ("Resource.Water", 20, 30, 5)]),
    ("Zone.Passenger.Restaurant", "Restaurant Le Zénith", "Tables dressées pour un diner qui n'a jamais eu lieu.",
     ["Zone.Trait.Luxury"], 5, 0.3, True,
     [("Resource.Food.Fresh", 5, 5, 0), ("Resource.Valuables", 8, 8, 0)]),
    ("Zone.Passenger.Shops", "Galerie marchande", "Vitrines éteintes, quelques kiosques encore alimentés.",
     ["Zone.Trait.Luxury"], 7, 0.4, True,
     [("Resource.Valuables", 10, 10, 0), ("Resource.Medical", 3, 3, 0), ("Resource.Food.Preserved", 4, 4, 0), ("Resource.Ammo", 3, 3, 0)]),
    ("Zone.Passenger.Suites", "Suites passagers", "Couloirs feutrés, portes ouvertes. Personne ne répond.",
     ["Zone.Trait.Luxury", "Zone.Trait.Dark"], 9, 0.5, False,
     [("Resource.Valuables", 15, 15, 0), ("Resource.Medical", 4, 4, 0), ("Resource.Weapons", 2, 2, 0), ("Resource.Ammo", 6, 6, 0)]),
    ("Zone.Technical.Workshop", "Atelier de maintenance", "Établis, outillage, pièces détachées.",
     ["Zone.Trait.Industrial"], 6, 0.35, True,
     [("Resource.Parts", 12, 12, 0), ("Resource.Tools", 6, 6, 0), ("Resource.Ammo", 4, 4, 0), ("Resource.Power", 3, 3, 0)]),
    ("Zone.Technical.Substation", "Sous-station B", "Le cœur électrique de la section. Quelque chose y vit.",
     ["Zone.Trait.Industrial", "Zone.Trait.Dark"], 10, 0.6, True,
     [("Resource.Parts", 10, 10, 0), ("Resource.Power", 5, 5, 0), ("Resource.Tools", 3, 3, 0)]),
    ("Zone.Technical.Ducts", "Gaines techniques", "Étroites, brûlantes, pleines de bruits.",
     ["Zone.Trait.Industrial", "Zone.Trait.Dark", "Zone.Trait.Cramped", "Zone.Trait.Infested"], 7, 0.7, True,
     [("Resource.Parts", 4, 4, 0)]),
    ("Zone.Medbay.Pharmacy", "Pharmacie de l'infirmerie", "Armoires à médicaments sous scellés.",
     ["Zone.Trait.Crew", "Zone.Trait.Sealed"], 4, 0.3, True,
     [("Resource.Medical", 10, 10, 1.5)]),
    ("Zone.Security", "Poste de sécurité", "Armurerie et caméras. Verrouillé depuis l'incident.",
     ["Zone.Trait.Crew", "Zone.Trait.Sealed"], 6, 0.45, False,
     [("Resource.Weapons", 4, 4, 0), ("Resource.Ammo", 14, 14, 0), ("Resource.Information", 2, 2, 0), ("Resource.Power", 2, 2, 0)]),
    ("Zone.Cargo", "Soute cargo", "Immense, froide, noire. Des tonnes de réserves.",
     ["Zone.Trait.Industrial", "Zone.Trait.Cold", "Zone.Trait.Dark"], 12, 0.55, False,
     [("Resource.Food.Preserved", 25, 25, 0), ("Resource.Parts", 15, 15, 0), ("Resource.Fuel", 10, 10, 0), ("Resource.Power", 6, 6, 0), ("Resource.Ammo", 5, 5, 0)]),
]


def asset_name_of_zone(zone_tag):
    return "DA_Zone_" + zone_tag.split(".", 1)[1].replace(".", "_")


def build_zones():
    log("Zones")
    for (ztag, name, desc, traits, travel, danger, known, stocks) in ZONES:
        asset = make_asset(ZONE_DIR, asset_name_of_zone(ztag), unreal.ZoneDefinition)
        if not asset:
            continue
        setp(asset, "ZoneTag", tag(ztag))
        setp(asset, "DisplayName", text(name))
        setp(asset, "Description", text(desc))
        setp(asset, "ZoneTraits", tags(*traits))
        setp(asset, "TravelCost", float(travel))
        setp(asset, "Danger01", float(danger))
        setp(asset, "bKnownAtStart", known)
        lines = []
        for (res, initial, maximum, regen) in stocks:
            s = unreal.ZoneResourceStock()
            setp(s, "Resource", tag(res))
            setp(s, "InitialAmount", float(initial))
            setp(s, "MaxAmount", float(maximum))
            setp(s, "RegenPerDay", float(regen))
            lines.append(s)
        setp(asset, "Resources", lines)
        save(asset)
        log("  + %s" % ztag)


# --------------------------------------------------------------------------------------------
# 2. Gear
# --------------------------------------------------------------------------------------------
# name, display, tag, skill bonus, success, protection, combat, carry, wear/mission, wear/fight, break/fight
GEAR = [
    ("DA_Gear_PistoletService", "Pistolet de service", "Dispatch.Gear.Weapon", {"Combat": 2}, 0.0, 0.0, 0.35, 0, 0.03, 0.10, 0.03),
    ("DA_Gear_FusilPompe", "Fusil à pompe", "Dispatch.Gear.Weapon", {"Combat": 3}, 0.0, 0.0, 0.55, 0, 0.04, 0.15, 0.05),
    ("DA_Gear_PiedDeBiche", "Pied-de-biche", "Dispatch.Gear.Tool", {"Engineering": 1, "Combat": 1}, 0.03, 0.0, 0.15, 0, 0.02, 0.05, 0.01),
    ("DA_Gear_TrousseSecours", "Trousse de secours", "Dispatch.Gear.Tool", {"Medical": 2}, 0.0, 0.10, 0.0, 0, 0.25, 0.0, 0.0),
    ("DA_Gear_GiletProtection", "Gilet de protection", "Dispatch.Gear.Armor", {}, 0.0, 0.30, 0.0, 0, 0.10, 0.10, 0.0),
    ("DA_Gear_LampeFrontale", "Lampe frontale", "Dispatch.Gear.Tool", {"Logistics": 1}, 0.05, 0.0, 0.0, 0, 0.05, 0.0, 0.0),
    ("DA_Gear_SacExpedition", "Sac d'expédition", "Dispatch.Gear.Tool", {}, 0.0, 0.0, 0.0, 4, 0.05, 0.0, 0.0),
]


def build_gear():
    log("Gear")
    for (name, display, gtag, bonus, success, protection, combat, carry, wear, wear_fight, brk) in GEAR:
        asset = make_asset(GEAR_DIR, name, unreal.DispatchGearDefinition)
        if not asset:
            continue
        stats = unreal.DispatchGearStats()
        setp(stats, "DisplayName", text(display))
        setp(stats, "GearTag", tag(gtag))
        setp(stats, "SkillBonus10", {skill(k): v for k, v in bonus.items()})
        setp(stats, "SuccessBonus01", success)
        setp(stats, "Protection01", protection)
        setp(stats, "CombatPower01", combat)
        setp(stats, "CarryBonus", float(carry))
        setp(stats, "WearPerMission01", wear)
        setp(stats, "WearPerEncounter01", wear_fight)
        setp(stats, "BreakChancePerEncounter01", brk)
        setp(asset, "Stats", stats)
        save(asset)
        log("  + %s" % name)


# --------------------------------------------------------------------------------------------
# 3. Crew
# --------------------------------------------------------------------------------------------
# asset, id, name, role, bio, skills, traits, carry, toughness, composure, gear, in crew at start
CREW = [
    ("DA_Crew_Mara", "Mara", "Mara Okafor", "Mécanicienne", "Douze ans dans les coursives techniques. Parle aux machines, moins aux gens.",
     {"Engineering": 7, "Logistics": 5, "Combat": 3, "Science": 3}, ["Dispatch.Trait.Mechanic"], 4, 0.10, 0.30, ["DA_Gear_PiedDeBiche"], True),
    ("DA_Crew_Ilya", "Ilya", "Ilya Varga", "Agent de sécurité", "Ancien militaire. Le seul à avoir déjà tiré sur quelque chose de vivant.",
     {"Combat": 7, "Security": 6, "Logistics": 3}, ["Dispatch.Trait.Veteran"], 4, 0.25, 0.45, ["DA_Gear_PistoletService"], True),
    ("DA_Crew_Sofia", "Sofia", "Sofia Lind", "Infirmière", "Elle a recousu la moitié de l'équipage. Elle tremble, mais elle y va.",
     {"Medical": 8, "Science": 4, "Diplomacy": 4}, ["Dispatch.Trait.Medic"], 4, 0.05, 0.20, ["DA_Gear_TrousseSecours"], True),
    ("DA_Crew_Theo", "Theo", "Théo Marchal", "Commis de cuisine", "Connaît chaque réserve du vaisseau. Déteste les espaces confinés.",
     {"Logistics": 6, "Combat": 2, "Diplomacy": 3}, ["Dispatch.Trait.Scavenger", "Dispatch.Trait.Claustrophobic"], 6, 0.05, 0.10, [], True),
    ("DA_Crew_Nadia", "Nadia", "Nadia Ferrand", "Pilote de navette", "Disparue près des suites au début de l'incident.",
     {"Science": 6, "Engineering": 5, "Combat": 3}, [], 4, 0.10, 0.35, [], False),
    ("DA_Crew_Bram", "Bram", "Bram Keller", "Steward en chef", "Il a enfermé des passagers pour les protéger. Il ne sait plus où.",
     {"Diplomacy": 7, "Logistics": 5, "Security": 3}, ["Dispatch.Trait.Coward"], 5, 0.0, 0.05, [], False),
]


def build_crew():
    log("Crew")
    for (name, agent_id, display, role, bio, skills, traits, carry, tough, comp, gear, at_start) in CREW:
        asset = make_asset(CREW_DIR, name, unreal.DispatchAgentProfile)
        if not asset:
            continue
        setp(asset, "AgentId", unreal.Name(agent_id))
        setp(asset, "DisplayName", text(display))
        setp(asset, "Role", text(role))
        setp(asset, "Biography", text(bio))
        setp(asset, "SkillRatings10", {skill(k): v for k, v in skills.items()})
        setp(asset, "Traits", tags(*traits))
        setp(asset, "CarryCapacity", float(carry))
        setp(asset, "Toughness01", tough)
        setp(asset, "Composure01", comp)
        loadout = []
        for g in gear:
            entry = unreal.DispatchLoadoutEntry()
            setp(entry, "Item", soft("%s/%s" % (GEAR_DIR, g)))
            setp(entry, "Condition01", 1.0)
            loadout.append(entry)
        setp(asset, "StartingLoadout", loadout)
        setp(asset, "bInCrewAtStart", at_start)
        save(asset)
        log("  + %s" % name)
    build_player_profile()


def build_player_profile():
    """The character the player starts with. Not in CREW: the Dispatch only meets them once they
    fall in a mission (DispatchPlayerRecovery), then they are a crew member like the others."""
    asset = make_asset(CREW_DIR, "DA_Crew_Officer", unreal.DispatchAgentProfile)
    if not asset:
        return
    setp(asset, "AgentId", unreal.Name("Officer"))
    setp(asset, "DisplayName", text("L'Officier"))
    setp(asset, "Role", text("Officier de quart"))
    setp(asset, "Biography", text("De quart en salle de commandes quand tout a commencé."))
    setp(asset, "SkillRatings10", {skill(k): v for k, v in {"Engineering": 4, "Logistics": 4, "Combat": 4, "Security": 4}.items()})
    setp(asset, "CarryCapacity", 4.0)
    setp(asset, "Toughness01", 0.1)
    setp(asset, "Composure01", 0.3)
    setp(asset, "bInCrewAtStart", False)
    save(asset)
    log("  + DA_Crew_Officer")


# --------------------------------------------------------------------------------------------
# 4. Radio lines (French)
# --------------------------------------------------------------------------------------------
RADIO = {
    "Departure": ["{Agent} : On part. Gardez la ligne ouverte.", "{Agent} : En route pour {Zone}.", "{Agent} : Bien reçu. On y va."],
    "Arrival": ["{Agent} : On est a {Zone}. Ca sent mauvais ici.", "{Agent} : Arrivés. Pas un bruit.", "{Agent} : {Zone}. Les lumières sont mortes."],
    "WorkSuccess": ["{Agent} : C'est bon, on a {Amount} de {Resource}. On rentre.", "{Agent} : Sacs pleins. Retour."],
    "WorkPartial": ["{Agent} : On n'a pas tout. {Amount} de {Resource}, c'est mieux que rien.", "{Agent} : On a dû laisser des choses. On rentre."],
    "WorkFailure": ["{Agent} : Rien. On n'a rien pu prendre.", "{Agent} : C'est fichu ici. On decroche."],
    "ZoneEmpty": ["{Agent} : Il ne reste presque plus rien a {Zone}. Faudra chercher ailleurs.", "{Agent} : {Zone} est à sec."],
    "BackInShip": ["{Agent} : Sas franchi. On est rentrés.", "{Agent} : De retour. Quelqu'un ferme derrière nous ?"],
    "AgentLost": ["{Agent} ne répond plus.", "On a perdu le contact avec {Agent}.", "{Agent}... {Agent}, tu m'entends ?"],
    "SignalLost": ["Plus aucun signal de l'équipe.", "Le canal grésille. Puis plus rien."],
    "Recalled": ["{Agent} : Compris, on fait demi-tour.", "{Agent} : On rentre. Tant pis."],
    "Refusal": ["{Agent} : Non. Pas cette fois. Envoyez quelqu'un d'autre.", "{Agent} : Je ne retourne pas là-bas."],
    "LowSupply": ["Réserves de {Resource} : {Amount} jours, pas plus.", "Il faudra bientôt aller chercher du {Resource}."],
    "Recruited": ["{Agent} a rejoint l'équipage.", "{Agent} est avec nous maintenant."],
    "AgentInjured": ["{Agent} est blessé !", "{Agent} : Ah ! Je suis touché..."],
    "GearBroken": ["{Agent} : Mon {Resource} vient de lâcher.", "{Agent} : {Resource}, hors service."],
    "SupplyOut": ["Plus de {Resource}. L'équipage a faim.", "Réserves de {Resource} vides."],
    "AgentFound": ["{Agent} est vivant ! On l'a ramené.", "On a retrouvé {Agent}."],
    "Panic": ["{Agent} : Je peux pas... je peux plus respirer ici. Ça bouge, là-bas !", "{Agent} : On n'a rien à faire ici. On rentre. MAINTENANT."],
    "Fled": ["{Agent} vient de partir en courant, droit dans le noir.", "{Agent} a lâché sa lampe et a filé. Quelque part par là, dans la zone."],
    "Resting": ["{Agent} : Réveillez-moi s'il se passe quoi que ce soit. N'importe quoi.", "{Agent} : Juste deux heures. Juste deux."],
}


RESOURCE_NAMES = {
    "Resource.Food": "vivres", "Resource.Food.Fresh": "vivres frais", "Resource.Food.Preserved": "conserves",
    "Resource.Water": "eau", "Resource.Medical": "médicaments", "Resource.Ammo": "munitions", "Resource.Weapons": "armes",
    "Resource.Parts": "pièces", "Resource.Power": "cellules d'énergie", "Resource.Fuel": "carburant", "Resource.Tools": "outils",
    "Resource.Valuables": "objets de valeur", "Resource.Information": "données", "Resource.Compost": "compost",
}


def build_radio():
    log("Radio")
    asset = make_asset(RADIO_DIR, "DA_DispatchRadio_FR", unreal.DispatchRadioLines)
    if not asset:
        return
    for key, lines in RADIO.items():
        setp(asset, key, radio(lines))
    try:
        names = unreal.Map(unreal.GameplayTag, unreal.Text)
        for res, word in RESOURCE_NAMES.items():
            names[tag(res)] = text(word)
        setp(asset, "ResourceNames", names)
    except Exception as exc:
        fail("resource names not set (%s): fill ResourceNames by hand in DA_DispatchRadio_FR" % exc)
    save(asset)
    log("  + DA_DispatchRadio_FR")


# --------------------------------------------------------------------------------------------
# 5. Missions and their events
# --------------------------------------------------------------------------------------------
def effect(outer, cls, **props):
    e = unreal.new_object(cls, outer)
    for k, v in props.items():
        setp(e, k, v)
    return e


def event(outer, event_id, stages, base, effects, lines, **props):
    ev = unreal.new_object(unreal.DispatchMissionEvent, outer)
    setp(ev, "EventId", unreal.Name(event_id))
    setp(ev, "Stages", stages)
    setp(ev, "BaseChance01", base)
    for k, v in props.items():
        setp(ev, k, v)
    setp(ev, "Effects", [effect(ev, cls, **p) for (cls, p) in effects])
    setp(ev, "RadioLines", radio(lines))
    return ev


def common_events(mission):
    """Events every scavenging run can meet."""
    return [
        event(mission, "Creature", TRAVEL | WORK | RETURN, 0.05,
              [(unreal.DispatchEffect_Damage, {"DamageRange": v2(0.1, 0.4), "Condition": tag("Dispatch.Condition.Wounded"), "ConditionChance01": 0.6}),
               (unreal.DispatchEffect_Stress, {"StressRange": v2(0.1, 0.25)}),
               (unreal.DispatchEffect_ZoneDanger, {"Delta01": 0.1, "Source": unreal.Name("CreatureSighted")})],
              ["{Agent} : Il y a quelque chose... ça bouge !", "{Agent} : CONTACT ! Il nous fonce dessus !", "{Agent} : On l'a vu. Il nous a vus aussi."],
              bIsCombatEncounter=True, CombatChanceReduction=0.4, ChancePerZoneDanger=0.2,
              DifficultyMetric=unreal.DispatchMissionDifficultyMetric.MONSTER_CHANCE, ChancePerDifficultyPoint=0.03,
              Target=unreal.DispatchEventTarget.WEAKEST_AGENT, LogKind=tag("Dispatch.Log.Alert")),
        event(mission, "Blackout", TRAVEL | RETURN, 0.15,
              [(unreal.DispatchEffect_Stress, {"StressRange": v2(0.1, 0.2)}),
               (unreal.DispatchEffect_Delay, {"SecondsRange": v2(8.0, 20.0)})],
              ["{Agent} : Coupure. On avance à la lampe.", "{Agent} : Noir complet ici. On ralentit."],
              RequiredZoneTraits=tags("Zone.Trait.Dark"), Target=unreal.DispatchEventTarget.WHOLE_TEAM, bScalesWithDifficulty=False),
        event(mission, "JammedDoor", TRAVEL, 0.2,
              [(unreal.DispatchEffect_Delay, {"SecondsRange": v2(10.0, 25.0)})],
              ["{Agent} : Porte coincée. On force.", "{Agent} : Le sas ne répond plus, on passe par la gaine."],
              bMitigatedBySkill=True, MitigatingSkill=skill("Engineering"), ChanceReductionPerSkillPoint=0.02,
              DifficultyMetric=unreal.DispatchMissionDifficultyMetric.COMPLICATION_CHANCE, Target=unreal.DispatchEventTarget.MOST_SKILLED_AGENT),
        event(mission, "Debris", TRAVEL | WORK, 0.1,
              [(unreal.DispatchEffect_Damage, {"DamageRange": v2(0.05, 0.2), "bCanTakeDown": False})],
              ["{Agent} : Un panneau s'est effondré. Rien de grave... je crois."],
              DifficultyMetric=unreal.DispatchMissionDifficultyMetric.COMPLICATION_CHANCE, Target=unreal.DispatchEventTarget.RANDOM_AGENT),
        event(mission, "LuckyFind", WORK, 0.25,
              [(unreal.DispatchEffect_Find, {"bRandomFromZone": True})],
              ["{Agent} : Attendez, il y a autre chose ici. On prend.", "{Agent} : Un casier oublié. Bonne pioche."],
              DifficultyMetric=unreal.DispatchMissionDifficultyMetric.LOOT_CHANCE, ChancePerDifficultyPoint=0.04, ChancePerZoneDanger=0.0,
              Target=unreal.DispatchEventTarget.MOST_SKILLED_AGENT, MitigatingSkill=skill("Logistics")),
        event(mission, "Panic", WORK | RETURN, 0.2,
              [(unreal.DispatchEffect_Stress, {"StressRange": v2(0.2, 0.35)}),
               (unreal.DispatchEffect_LoseAgent, {"Chance01": 0.35, "bDead": False})],
              ["{Agent} : Je peux pas... je peux plus respirer ici...", "{Agent} s'est mis à courir. On l'a perdu de vue."],
              RequiredZoneTraits=tags("Zone.Trait.Cramped"), RequiredAgentTraits=tags("Dispatch.Trait.Claustrophobic"),
              Target=unreal.DispatchEventTarget.RANDOM_AGENT, LogKind=tag("Dispatch.Log.Alert"), bScalesWithDifficulty=False),
        event(mission, "Ambush", WORK, 0.05,
              [(unreal.DispatchEffect_Damage, {"DamageRange": v2(0.3, 0.7)}),
               (unreal.DispatchEffect_TurnBack, {}),
               (unreal.DispatchEffect_ZoneDanger, {"Delta01": 0.2, "Source": unreal.Name("Ambush")})],
              ["{Agent} : Ils sont plusieurs ! Repli ! REPLI !"],
              RequiredZoneTraits=tags("Zone.Trait.Infested"), bIsCombatEncounter=True, CombatChanceReduction=0.3, ChancePerZoneDanger=0.3,
              Target=unreal.DispatchEventTarget.WHOLE_TEAM, LogKind=tag("Dispatch.Log.Alert")),
    ]


# asset, title, description, type, haul, preference, skills, agents, base chance, travel/work ranges, extras
MISSIONS = [
    ("DA_DM_Vivres", "Ravitaillement : vivres", "Ramener de quoi nourrir l'équipage. L'équipe ira là où il en reste.",
     "Dispatch.Mission.Scavenge", "Resource.Food", "BALANCED", {"Logistics": 0.6, "Combat": 0.4}, (1, 3), 0.65, {}),
    ("DA_DM_Medicaments", "Ravitaillement : médicaments", "Les blessés ne guérissent pas sans soins.",
     "Dispatch.Mission.Scavenge", "Resource.Medical", "SAFEST", {"Medical": 0.6, "Logistics": 0.4}, (1, 2), 0.6, {}),
    ("DA_DM_Pieces", "Recuperer des pièces", "Pieces détachées pour les reparations et l'etabli.",
     "Dispatch.Mission.Scavenge", "Resource.Parts", "NEAREST", {"Engineering": 0.7, "Logistics": 0.3}, (1, 3), 0.6, {}),
    ("DA_DM_Munitions", "Trouver des munitions", "Les armes ne servent à rien sans munitions.",
     "Dispatch.Mission.Scavenge", "Resource.Ammo", "RICHEST", {"Combat": 0.5, "Security": 0.5}, (2, 3), 0.45, {"minDay": 2}),
]

# Explorations: zone to discover, title
EXPLORATIONS = [
    ("DA_DM_Explo_Serres", "Reconnaissance : serres", "Zone.Food.Hydroponics", "Si les serres tournent encore, on a de quoi tenir."),
    ("DA_DM_Explo_Soute", "Reconnaissance : soute cargo", "Zone.Cargo", "La soute est immense. Personne n'y est retourné."),
    ("DA_DM_Explo_Securite", "Reconnaissance : poste de sécurité", "Zone.Security", "L'armurerie est verrouillée depuis l'incident."),
    ("DA_DM_Explo_Suites", "Reconnaissance : suites", "Zone.Passenger.Suites", "Des passagers s'y sont peut-être enfermés."),
]

# Repairs (DispatchShipWorldBridge): never offered at random, the bridge offers them in the zone of a
# matching incident and a success resolves it. asset, title, description, skills, agents, base chance
REPAIRS = [
    ("DA_DM_Repair_Power", "Réparation : courant", "Une sous-station a lâché. Quelqu'un doit aller réarmer les disjoncteurs.",
     {"Engineering": 0.8, "Security": 0.2}, (1, 2), 0.75),
    ("DA_DM_Repair_Fire", "Intervention : incendie", "Un feu gagne une zone. Extincteurs, portes coupe-feu, et vite.",
     {"Engineering": 0.5, "Medical": 0.2, "Combat": 0.3}, (2, 3), 0.7),
    ("DA_DM_Repair_Hull", "Colmater une brèche", "La coque fuit. Il faut sceller la section avant qu'elle se vide.",
     {"Engineering": 0.9, "Science": 0.1}, (2, 3), 0.6),
    ("DA_DM_Repair_Gravity", "Relancer la gravité", "Le générateur de gravité de la zone a décroché.",
     {"Engineering": 0.6, "Science": 0.4}, (1, 2), 0.6),
    # Metro (MetroIncidentBridge raises Incident.Transit.Breakdown / Incident.Transit.TrackDamage)
    ("DA_DM_Repair_MetroTrain", "Dépanner une rame", "Une rame est immobilisée dans le tunnel. Il faut descendre la remettre en marche.",
     {"Engineering": 0.7, "Combat": 0.3}, (1, 2), 0.6),
    ("DA_DM_Repair_MetroTrack", "Dégager la voie", "Débris et rail tordu dans le tunnel : la ligne est coupée jusqu'à ce qu'on dégage.",
     {"Engineering": 0.6, "Combat": 0.2, "Security": 0.2}, (2, 3), 0.55),
    # Organic growth (OrganicGrowthShipWorldBridge raises Incident.Growth; a repair burns it back a little)
    ("DA_DM_Repair_Growth", "Brûler la végétation", "Ça pousse dans les gaines et ça étouffe les installations. Chalumeaux, gants, et on ne touche à rien.",
     {"Engineering": 0.4, "Science": 0.3, "Combat": 0.3}, (2, 3), 0.7),
]


# Hydroponic farms (HydroponicsDispatchBridge offers them, Docs/Vivres).
# asset, title, description, what is brought back, skills, agents, base chance
FARMING = [
    ("DA_DM_Serre_Relancer", "Relancer la serre", "Pompes noyées, rampes éteintes. Une heure de travail, et on mange à nouveau quelque chose qui pousse.",
     None, {"Engineering": 0.6, "Science": 0.4}, (1, 2), 0.75),
    ("DA_DM_Serre_Entretenir", "Entretenir la serre", "Arracher ce qui est mort et ce qui n'a rien à faire là, verser le compost. Ingrat, et nécessaire.",
     None, {"Science": 0.5, "Logistics": 0.5}, (1, 2), 0.8),
    ("DA_DM_Serre_Recolter", "Récolter la serre", "C'est mûr. Dans un jour ou deux, ce sera perdu.",
     "Resource.Food.Fresh", {"Logistics": 0.7, "Science": 0.3}, (1, 2), 0.85),
]


def setup_mission_common(asset, title, desc, mtype, skills, agents, base):
    setp(asset, "missionId", unreal.Name(asset.get_name()))
    setp(asset, "title", text(title))
    setp(asset, "description", text(desc))
    setp(asset, "missionMode", unreal.DispatchMissionMode.DISPATCH)
    setp(asset, "missionType", tag(mtype))
    model = unreal.DispatchMissionSuccessModel()
    setp(model, "baseSuccessChance01", base)
    setp(model, "skillWeights", {skill(k): v for k, v in skills.items()})
    setp(model, "minAgents", agents[0])
    setp(model, "maxAgents", agents[1])
    setp(asset, "successModel", model)
    setp(asset, "workDurationRangeSec", v2(20.0, 40.0))
    setp(asset, "offerTimeLimitMinSec", 90.0)
    setp(asset, "offerTimeLimitMaxSec", 180.0)


def build_missions():
    log("Missions")
    for (name, title, desc, mtype, haul, pref, skills, agents, base, extra) in MISSIONS:
        asset = make_asset(MISSION_DIR, name, unreal.DispatchMissionDefinition)
        if not asset:
            continue
        setup_mission_common(asset, title, desc, mtype, skills, agents, base)
        setp(asset, "haulResource", tag(haul))
        setp(asset, "zonePreference", getattr(unreal.DispatchZonePreference, pref))
        setp(asset, "minResourceInZone", 2.0)
        setp(asset, "bonusFindAmount", 2.0)
        for k, v in extra.items():
            setp(asset, k, v)
        setp(asset, "events", common_events(asset))
        save(asset)
        log("  + %s" % name)

    for (name, title, zone, desc) in EXPLORATIONS:
        asset = make_asset(MISSION_DIR, name, unreal.DispatchMissionDefinition)
        if not asset:
            continue
        setup_mission_common(asset, title, desc, "Dispatch.Mission.Explore", {"Science": 0.4, "Security": 0.3, "Combat": 0.3}, (1, 2), 0.65)
        setp(asset, "targetZone", tag(zone))
        setp(asset, "bRepeatable", False)
        setp(asset, "offerWeight", 0.6)
        evs = common_events(asset)
        evs.append(event(asset, "Discover", WORK, 1.0,
                         [(unreal.DispatchEffect_DiscoverZone, {"Zone": tag(zone)})],
                         ["{Agent} : On y est. Je vous envoie ce qu'on voit.", "{Agent} : Zone repérée. On pourra y revenir."],
                         bScalesWithDifficulty=False, ChancePerZoneDanger=0.0, Target=unreal.DispatchEventTarget.MOST_SKILLED_AGENT,
                         MitigatingSkill=skill("Science")))
        setp(asset, "events", evs)
        save(asset)
        log("  + %s" % name)

    for (name, title, desc, skills, agents, base) in REPAIRS:
        asset = make_asset(MISSION_DIR, name, unreal.DispatchMissionDefinition)
        if not asset:
            continue
        setup_mission_common(asset, title, desc, "Dispatch.Mission.Repair", skills, agents, base)
        setp(asset, "bScriptOnly", True)
        setp(asset, "bRequestable", False)
        setp(asset, "maxConcurrent", 4)
        setp(asset, "workDurationRangeSec", v2(25.0, 50.0))
        setp(asset, "events", common_events(asset))
        save(asset)
        log("  + %s" % name)

    for (name, title, desc, haul, skills, agents, base) in FARMING:
        asset = make_asset(MISSION_DIR, name, unreal.DispatchMissionDefinition)
        if not asset:
            continue
        setup_mission_common(asset, title, desc, "Dispatch.Mission.Scavenge" if haul else "Dispatch.Mission.Repair", skills, agents, base)
        if haul:
            setp(asset, "haulResource", tag(haul))
        setp(asset, "bScriptOnly", True)
        setp(asset, "bRequestable", False)
        setp(asset, "maxConcurrent", 2)
        setp(asset, "workDurationRangeSec", v2(25.0, 50.0))
        setp(asset, "events", common_events(asset))
        save(asset)
        log("  + %s" % name)

    # Purge (CreatureNestsDispatchBridge): offered in a zone whose known nests weigh enough; a
    # success burns the biggest nests there. Never offered at random.
    asset = make_asset(MISSION_DIR, "DA_DM_Purge_Nids", unreal.DispatchMissionDefinition)
    if asset:
        setup_mission_common(asset, "Purger les nids", "Des nids grossissent dans la zone. Lance-flammes, charges, et ne rien laisser.",
                             "Dispatch.Mission.Repair", {"Combat": 0.5, "Engineering": 0.3, "Security": 0.2}, (2, 3), 0.65)
        setp(asset, "bScriptOnly", True)
        setp(asset, "bRequestable", False)
        setp(asset, "maxConcurrent", 3)
        setp(asset, "workDurationRangeSec", v2(30.0, 60.0))
        setp(asset, "events", common_events(asset))
        save(asset)
        log("  + DA_DM_Purge_Nids")

    # Survivors: the crew may come back with someone (one of the profiles not yet in the crew).
    asset = make_asset(MISSION_DIR, "DA_DM_Survivants", unreal.DispatchMissionDefinition)
    if asset:
        setup_mission_common(asset, "Chercher des survivants", "Des appels faibles sur le canal des passagers.",
                             "Dispatch.Mission.Rescue", {"Diplomacy": 0.4, "Medical": 0.3, "Combat": 0.3}, (1, 3), 0.7)
        # A zone with a definition: Zone.Passenger has none, so the trip was free and without danger.
        setp(asset, "targetZone", tag("Zone.Passenger.Suites"))
        setp(asset, "minDay", 2)
        # The only way to bring back someone missing without going out in person: a lone survivor can go.
        setp(asset, "offerWeight", 0.8)
        evs = common_events(asset)
        evs.append(event(asset, "Survivor", WORK, 0.6,
                         [(unreal.DispatchEffect_RecruitSurvivor, {})],
                         ["{Agent} : On a quelqu'un ! Vivant ! On le ramène."],
                         DifficultyMetric=unreal.DispatchMissionDifficultyMetric.LOOT_CHANCE, ChancePerDifficultyPoint=0.03,
                         ChancePerZoneDanger=0.0, bMitigatedBySkill=False, Target=unreal.DispatchEventTarget.MOST_SKILLED_AGENT))
        setp(asset, "events", evs)
        save(asset)
        log("  + DA_DM_Survivants")


# --------------------------------------------------------------------------------------------
def main():
    for step in (build_zones, build_gear, build_crew, build_radio, build_missions):
        try:
            step()
        except Exception as exc:  # keep going: every step is independent
            fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[dispatch] ! " + f)


main()
