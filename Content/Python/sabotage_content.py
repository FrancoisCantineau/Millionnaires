"""Unreal console: py sabotage_content.py [--dry] [--overwrite]

Creates the starting DATA of the sabotage investigation and of the barricaded survivors
(no level is touched):
  /Game/30-Game_Settings/Data/Sabotage/DA_SabotageCase_Gala            the case: 6 suspects, 8 traits
  /Game/30-Game_Settings/Data/Sabotage/DA_Incident_UnauthorizedAccess  dashboard alert while an act is prepared
  /Game/30-Game_Settings/Data/Survivors/DA_Survivor_*                  4 survivors and their deals
  /Game/30-Game_Settings/Data/Item/DA_Item_Credits, _CasinoChips, _Insulin   money, fake money, insulin

Config/DefaultGame.ini already points the Sabotage settings at these assets (same names).
Existing assets are left alone unless --overwrite. Every asset is independent: a failure is
reported in the summary (Output Log, LogPython, prefix [sabotage]) and the rest still runs.
Placing sites, clues, the board and the survivors in a level is done by hand (see
Docs/Sabotage/README.md).
"""
import re
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv
OVERWRITE = "--overwrite" in sys.argv

ROOT = "/Game/30-Game_Settings/Data"
SABOTAGE_DIR = ROOT + "/Sabotage"
SURVIVOR_DIR = ROOT + "/Survivors"
ITEM_DIR = ROOT + "/Item"

report = []
failures = []


def log(msg):
    unreal.log("[sabotage] " + msg)
    report.append(msg)


def fail(msg):
    unreal.log_warning("[sabotage] ! " + msg)
    failures.append(msg)


# --------------------------------------------------------------------------------------------
# Helpers (same as dispatch_content.py)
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


def load(path):
    obj = unreal.load_asset(path)
    if not obj and not DRY:
        fail("missing asset %s" % path)
    return obj


def new(cls, outer, **props):
    obj = unreal.new_object(cls, outer)
    for k, v in props.items():
        setp(obj, k, v)
    return obj


def line(subtitle):
    entry = unreal.SurvivorLine()
    setp(entry, "Subtitle", text(subtitle))
    return entry


def lines(*subtitles):
    return [line(s) for s in subtitles]


# --------------------------------------------------------------------------------------------
# 1. Items: money, fake money, insulin
# --------------------------------------------------------------------------------------------
def build_items():
    log("Items")
    item = make_asset(ITEM_DIR, "DA_Item_Credits", unreal.ItemDefinition)
    if item:
        setp(item, "DisplayName", text("Crédits"))
        setp(item, "Description", text("Puces de crédit du bord. Rares depuis l'incident."))
        setp(item, "StackingType", unreal.ItemStackingType.STACKABLE)
        setp(item, "MaxStackSize", 999)
        fragment = new(unreal.CurrencyItemFragment, item, ValuePerUnit=1)
        setp(fragment, "CurrencyTag", tag("Currency.Credits"))
        setp(item, "Fragments", [fragment])
        save(item)
        log("  + DA_Item_Credits")

    item = make_asset(ITEM_DIR, "DA_Item_CasinoChips", unreal.ItemDefinition)
    if item:
        # Looks like money, is not money: what a lying survivor pays with.
        setp(item, "DisplayName", text("Crédits ?"))
        setp(item, "Description", text("Des jetons du casino du bord, maquillés en puces de crédit. Sans valeur."))
        setp(item, "StackingType", unreal.ItemStackingType.STACKABLE)
        setp(item, "MaxStackSize", 999)
        save(item)
        log("  + DA_Item_CasinoChips")

    item = make_asset(ITEM_DIR, "DA_Item_Insulin", unreal.ItemDefinition)
    if item:
        setp(item, "DisplayName", text("Insuline"))
        setp(item, "Description", text("Un stylo d'insuline, encore froid. Quelqu'un en a besoin."))
        setp(item, "StackingType", unreal.ItemStackingType.STACKABLE)
        setp(item, "MaxStackSize", 5)
        setp(item, "Categories", tags("Item.Medical.Insulin"))
        save(item)
        log("  + DA_Item_Insulin")


# --------------------------------------------------------------------------------------------
# 2. The case
# --------------------------------------------------------------------------------------------
TRAITS = [
    # tag, board label ("Le coupable ..."), clue title, clue description
    ("Sabotage.Trait.Cigar", "fume le cigare",
     "Un mégot de cigare", "Encore tiède, écrasé contre le boîtier. Quelqu'un a pris son temps."),
    ("Sabotage.Trait.LeftHanded", "est gaucher",
     "Un câble sectionné", "Les entailles partent de la droite vers la gauche : la main d'un gaucher."),
    ("Sabotage.Trait.TechAccess", "a un badge d'accès technique",
     "Le journal de la porte", "« Badge technique valide. Accès accordé. » Aucune effraction."),
    ("Sabotage.Trait.Perfume", "porte un parfum de luxe",
     "Une odeur de parfum", "Lourde, sucrée, hors de prix. Elle flotte encore près du disjoncteur."),
    ("Sabotage.Trait.Electrician", "s'y connaît en électricité",
     "Un disjoncteur shunté", "Travail propre, fils dénudés à la bonne longueur. Un professionnel."),
    ("Sabotage.Trait.Network", "agit à distance, par le réseau du vaisseau",
     "Un ordre de coupure", "La console affiche un ordre envoyé par le réseau. Personne n'est venu ici."),
    ("Sabotage.Trait.Heavy", "est grand et lourd",
     "Une grille tordue", "La grille du conduit a cédé sous un poids important."),
    ("Sabotage.Trait.Gloves", "porte des gants de cuir",
     "Des traces de gants", "Aucune empreinte. Juste le grain d'un cuir fin sur la poussière."),
]

SUSPECTS = [
    # id, name, description, kind, traits, culprit weight, known from start, preferred zones
    ("Vandermeer", "Cornelius Vandermeer",
     "Magnat du fret spatial, barricadé dans la suite Orion. Il en veut à la compagnie.",
     "Sabotage.SuspectKind.Person", ["Sabotage.Trait.Cigar", "Sabotage.Trait.Heavy", "Sabotage.Trait.Perfume"],
     1.0, False, ["Zone.Passenger"]),
    ("Lenoir", "Isadora Lenoir",
     "Héritière, terrifiée par le noir. Son père possédait un tiers du vaisseau.",
     "Sabotage.SuspectKind.Person", ["Sabotage.Trait.Perfume", "Sabotage.Trait.LeftHanded", "Sabotage.Trait.Gloves"],
     1.0, False, ["Zone.Passenger"]),
    ("Massa", "Dr Aurelio Massa",
     "Chirurgien esthétique des passagers. Calme, trop calme.",
     "Sabotage.SuspectKind.Person", ["Sabotage.Trait.Gloves", "Sabotage.Trait.LeftHanded", "Sabotage.Trait.Heavy"],
     1.0, False, ["Zone.Medbay", "Zone.Passenger"]),
    ("Roux", "Valentin Roux",
     "Croupier du casino. Il trafiquait les tables, dit-on.",
     "Sabotage.SuspectKind.Person", ["Sabotage.Trait.Electrician", "Sabotage.Trait.Gloves", "Sabotage.Trait.Cigar"],
     1.0, False, ["Zone.Passenger", "Zone.Technical"]),
    ("Brandt", "Hugo Brandt",
     "Chef mécanicien, porté disparu depuis l'incident. Il avait les clés de tout.",
     "Sabotage.SuspectKind.Person", ["Sabotage.Trait.TechAccess", "Sabotage.Trait.Electrician", "Sabotage.Trait.Cigar"],
     1.0, True, ["Zone.Technical", "Zone.Engine"]),
    ("Meridian", "MERIDIAN",
     "L'IA du vaisseau. Elle répond à tout, poliment. Elle contrôle tout, aussi.",
     "Sabotage.SuspectKind.Machine", ["Sabotage.Trait.Network", "Sabotage.Trait.TechAccess"],
     1.0, True, []),
]


def build_case():
    log("Case")
    alert = make_asset(SABOTAGE_DIR, "DA_Incident_UnauthorizedAccess", unreal.IncidentDefinition)
    if alert:
        setp(alert, "IncidentTag", tag("Incident.Security.Access"))
        setp(alert, "Title", text("Accès non autorisé"))
        setp(alert, "Description", text("Une présence a été détectée dans une zone fermée."))
        setp(alert, "ResolutionHint", text("Aller voir sur place, vite."))
        setp(alert, "InitialSeverity", unreal.ShipIncidentSeverity.MINOR)
        setp(alert, "AutoResolveAfterSeconds", 150.0)
        setp(alert, "bTriggersAlarm", False)
        save(alert)
        log("  + DA_Incident_UnauthorizedAccess")

    case = make_asset(SABOTAGE_DIR, "DA_SabotageCase_Gala", unreal.SabotageCase)
    if not case:
        return
    setp(case, "Title", text("Enquête : les pannes du gala"))

    infos = []
    for trait, label, clue_title, clue_desc in TRAITS:
        info = unreal.SabotageTraitInfo()
        setp(info, "Trait", tag(trait))
        setp(info, "Label", text(label))
        setp(info, "ClueTitle", text(clue_title))
        setp(info, "ClueDescription", text(clue_desc))
        infos.append(info)
    setp(case, "Traits", infos)

    suspects = []
    for sid, name, desc, kind, traits, weight, known, zones in SUSPECTS:
        suspect = unreal.SabotageSuspect()
        setp(suspect, "SuspectId", unreal.Name(sid))
        setp(suspect, "DisplayName", text(name))
        setp(suspect, "Description", text(desc))
        setp(suspect, "Kind", tag(kind))
        setp(suspect, "Traits", tags(*traits))
        setp(suspect, "CulpritWeight", weight)
        setp(suspect, "bKnownFromStart", known)
        setp(suspect, "PreferredZones", tags(*zones))
        suspects.append(suspect)
    setp(case, "Suspects", suspects)

    act = unreal.SabotageActSpec()
    setp(act, "ActTag", tag("Sabotage.Act.Power"))
    setp(act, "DisplayName", text("Coupure de courant"))
    setp(act, "PreparationSeconds", 120.0)
    setp(case, "Acts", [act])

    # One game day = 1800 s (Project Settings > Game Clock): first act after ~1/3 day, then
    # one every half day, sooner and sooner.
    setp(case, "FirstActAfterSeconds", 600.0)
    setp(case, "IntervalSeconds", unreal.Vector2D(700.0, 1100.0))
    setp(case, "IntervalScalePerAct", 0.85)
    setp(case, "MaxActs", 0)
    setp(case, "WrongAccusationDelayScale", 0.5)
    setp(case, "TraitsRevealedWhenCaught", 2)
    setp(case, "MaxWrongAccusations", 2)
    save(case)
    log("  + DA_SabotageCase_Gala")


# --------------------------------------------------------------------------------------------
# 3. Survivors
# --------------------------------------------------------------------------------------------
def deal(outer, deal_id, summary, offer, condition, rewards, done, min_trust=0.0, trust_gain=15.0,
         can_break=True, broken_rewards=None, broken_line=None, once_known=None, until_known=None):
    d = unreal.SurvivorDeal()
    setp(d, "DealId", unreal.Name(deal_id))
    setp(d, "Summary", text(summary))
    setp(d, "OfferLine", line(offer))
    if condition is not None:
        setp(d, "Condition", condition)
    setp(d, "Rewards", rewards)
    setp(d, "DoneLine", line(done))
    setp(d, "MinTrust", min_trust)
    setp(d, "TrustGain", trust_gain)
    setp(d, "bCanBreakPromise", can_break)
    setp(d, "BrokenRewards", broken_rewards or [])
    if broken_line:
        setp(d, "BrokenLine", line(broken_line))
    if once_known:
        setp(d, "OnceKnown", tag(once_known))
    if until_known:
        setp(d, "UntilKnown", tag(until_known))
    return d


def give_item(outer, item, quantity, unmet):
    cond = new(unreal.SurvivorCondition_GiveItem, outer, Item=item, Quantity=quantity)
    setp(cond, "UnmetLine", line(unmet))
    return cond


def reward_items(outer, item, quantity):
    return new(unreal.SurvivorReward_GiveItem, outer, Item=item, Quantity=quantity)


def reward_teach(outer, *knowledge):
    return new(unreal.SurvivorReward_Teach, outer, Knowledge=tags(*knowledge))


def testimony(outer, lie):
    # Class from the SurvivorsSabotageBridge plugin: missing if the bridge is disabled.
    cls = getattr(unreal, "SurvivorReward_SabotageTestimony", None)
    if cls is None:
        fail("SurvivorReward_SabotageTestimony missing (SurvivorsSabotageBridge disabled?)")
        return None
    return new(cls, outer, bLie=lie)


def zone_powered(outer, zone, unmet):
    cls = getattr(unreal, "SurvivorCondition_ZonePowered", None)
    if cls is None:
        fail("SurvivorCondition_ZonePowered missing (SurvivorsShipWorldBridge disabled?)")
        return None
    cond = new(cls, outer)
    setp(cond, "Zone", tag(zone))
    setp(cond, "UnmetLine", line(unmet))
    return cond


def survivor_asset(name, display, desc, honesty, trust, trust_to_open):
    asset = make_asset(SURVIVOR_DIR, name, unreal.SurvivorDefinition)
    if asset:
        setp(asset, "DisplayName", text(display))
        setp(asset, "Description", text(desc))
        setp(asset, "Honesty", honesty)
        setp(asset, "StartingTrust", trust)
        setp(asset, "TrustToOpen", trust_to_open)
    return asset


def build_survivors():
    log("Survivors")
    credits = load(ITEM_DIR + "/DA_Item_Credits")
    chips = load(ITEM_DIR + "/DA_Item_CasinoChips")
    insulin = load(ITEM_DIR + "/DA_Item_Insulin")
    medkit = load(ITEM_DIR + "/DA_Item_Medkit")
    ration = load(ITEM_DIR + "/DA_Item_Ration")
    battery = load(ITEM_DIR + "/DA_Item_Battery")

    # --- Vandermeer: rich, sick, a liar. Pays well, in fake money half the time.
    a = survivor_asset("DA_Survivor_Vandermeer", "Cornelius Vandermeer",
                       "Magnat du fret spatial, barricadé dans la suite Orion.", 0.3, 5.0, 70.0)
    if a:
        setp(a, "Deals", [
            deal(a, "Insulin", "Insuline contre 150 crédits",
                 "Vous êtes de l'équipage ? Enfin. Je suis diabétique, mon insuline est restée au restaurant. Rapportez-la-moi : cent cinquante crédits.",
                 give_item(a, insulin, 1, "Sans insuline je suis mort dans deux jours. Le restaurant, vous dis-je !"),
                 [reward_items(a, credits, 150)],
                 "Voilà votre argent. Comptez-le, si vous voulez.",
                 broken_rewards=[reward_items(a, chips, 150)]),
            deal(a, "Testimony", "Un repas contre ce qu'il sait",
                 "Ces pannes ne sont pas des accidents, j'en sais quelque chose. Deux rations, et je parle.",
                 give_item(a, ration, 2, "Deux rations. Je ne parle pas le ventre vide."),
                 [x for x in [testimony(a, False)] if x],
                 "Écoutez bien.",
                 min_trust=15.0,
                 broken_rewards=[x for x in [testimony(a, True)] if x]),
            deal(a, "Safe", "Le code du coffre Orion contre une trousse de soin",
                 "Le coffre du salon Orion est plein. Je vous donne le code contre une trousse de soin.",
                 give_item(a, medkit, 1, "Une trousse de soin d'abord."),
                 [reward_teach(a, "Knowledge.Code.OrionSafe")],
                 "Le code. Ne dites pas que ça vient de moi.",
                 min_trust=30.0),
        ])
        setp(a, "GreetingLines", lines("Qui est là ? Si vous êtes armé, restez où vous êtes."))
        setp(a, "IdleLines", lines("Je n'ai plus rien pour vous. Laissez-moi.", "Vous croyez que je vais ouvrir ? Jamais."))
        setp(a, "OpenDoorLines", lines("Bon. Entrez. Mais ne touchez à rien."))
        setp(a, "HostileLines", lines("Vous m'avez accusé devant tout le monde. Allez au diable."))
        setp(a, "DetainedLines", lines("Mes avocats vous ruineront."))
        save(a)
        log("  + DA_Survivor_Vandermeer")

    # --- Lenoir: honest, terrified of the dark. Asks for light, gives what she found.
    a = survivor_asset("DA_Survivor_Lenoir", "Isadora Lenoir",
                       "Héritière, enfermée dans sa suite depuis la première coupure.", 0.9, 15.0, 50.0)
    if a:
        cond = zone_powered(a, "Zone.Passenger.Suites", "Il fait toujours noir ici. S'il vous plaît.")
        setp(a, "Deals", [
            deal(a, "Light", "Rallumer le pont des suites",
                 "Il fait noir, si noir... Rallumez la lumière de notre pont, je vous en supplie. Je vous paierai.",
                 cond,
                 [reward_items(a, credits, 80)],
                 "La lumière... Merci. Prenez ça, c'est tout ce que j'ai sur moi.",
                 trust_gain=25.0),
            deal(a, "Testimony", "Ce qu'elle a vu",
                 "J'ai vu quelqu'un passer dans le couloir, la nuit de la première panne.",
                 None,
                 [x for x in [testimony(a, False)] if x],
                 "Je n'oublierai jamais ça.",
                 min_trust=30.0,
                 broken_rewards=[x for x in [testimony(a, True)] if x]),
            deal(a, "Log", "La page du journal du capitaine",
                 "J'ai trouvé une page arrachée du journal du capitaine. Je vous la donne contre une trousse de soin.",
                 give_item(a, medkit, 1, "Je me suis coupée en barricadant la porte. Une trousse de soin, s'il vous plaît."),
                 [reward_teach(a, "Sabotage.Hint", "Knowledge.Story.CaptainPage")],
                 "Tenez. Le capitaine savait quelque chose.",
                 min_trust=40.0, can_break=False),
            # The end of the game (ship_story/endings.py): only once the player knows what the message waits for.
            deal(a, "Signature", "Sa signature sur l'appel de détresse",
                 "Vous avez trouvé son message... Il attend mon nom, c'est ça ? Papa aurait signé tout de suite. Laissez-moi une minute.",
                 None,
                 [reward_teach(a, "Knowledge.Story.Signature")],
                 "Voilà. Lenoir, siège numéro quatre. Dites-leur qu'on aurait dû appeler plus tôt.",
                 min_trust=40.0, can_break=False,
                 once_known="Knowledge.Ending.SignatureWanted", until_known="Knowledge.Ending.CallSettled"),
        ])
        setp(a, "GreetingLines", lines("Il y a quelqu'un ? Ne partez pas, s'il vous plaît !"))
        setp(a, "IdleLines", lines("Revenez me voir. Je me sens moins seule quand vous passez."))
        setp(a, "OpenDoorLines", lines("Je vous fais confiance. Entrez."))
        setp(a, "HostileLines", lines("Comment avez-vous pu croire ça de moi ?"))
        setp(a, "DetainedLines", lines("..."))
        save(a)
        log("  + DA_Survivor_Lenoir")

    # --- Massa: medical trades, a code that may be wrong.
    a = survivor_asset("DA_Survivor_Massa", "Dr Aurelio Massa",
                       "Chirurgien des passagers, retranché dans son cabinet.", 0.6, 10.0, 60.0)
    if a:
        setp(a, "Deals", [
            deal(a, "Pharmacy", "Le code de la pharmacie contre une trousse",
                 "Je connais le code de la pharmacie des passagers. Une trousse de soin, et il est à vous.",
                 give_item(a, medkit, 1, "Une trousse de soin, je ne demande pas grand-chose."),
                 [reward_teach(a, "Knowledge.Code.Pharmacy")],
                 "Le code. Prenez ce qu'il vous faut, il n'y a plus personne à soigner.",
                 broken_rewards=[],
                 broken_line="Le code... Ah, je ne suis plus très sûr des deux derniers chiffres."),
            deal(a, "Testimony", "Deux piles contre son avis",
                 "Ma lampe va lâcher. Deux piles, et je vous dis ce que je pense de ces pannes.",
                 give_item(a, battery, 2, "Deux piles. La lumière, c'est la vie, ici."),
                 [x for x in [testimony(a, False)] if x],
                 "Voici mon diagnostic.",
                 min_trust=25.0,
                 broken_rewards=[x for x in [testimony(a, True)] if x]),
        ])
        setp(a, "GreetingLines", lines("Docteur Massa. Vous n'êtes pas blessé, j'espère ?"))
        setp(a, "IdleLines", lines("Je n'ai rien d'autre à vous proposer, mon ami."))
        setp(a, "OpenDoorLines", lines("Entrez donc. Ne faites pas attention au désordre."))
        setp(a, "HostileLines", lines("Je n'ai plus rien à vous dire."))
        setp(a, "DetainedLines", lines("Vous faites une erreur, vous savez."))
        save(a)
        log("  + DA_Survivor_Massa")

    # --- Roux: sells information for money (a money sink), often lies.
    a = survivor_asset("DA_Survivor_Roux", "Valentin Roux",
                       "Croupier du casino, caché dans la réserve des jetons.", 0.4, 10.0, 60.0)
    if a:
        setp(a, "Deals", [
            deal(a, "Radio", "Des piles pour sa radio",
                 "J'écoute la radio du bord, j'entends des choses. Deux piles pour ma radio, je vous paie soixante.",
                 give_item(a, battery, 2, "Deux piles, l'ami. Pas une de moins."),
                 [reward_items(a, credits, 60)],
                 "Marché conclu. Les comptes sont bons.",
                 broken_rewards=[reward_items(a, chips, 60)]),
            deal(a, "Testimony", "Une info contre 100 crédits",
                 "Vous voulez savoir qui joue avec les disjoncteurs ? Cent crédits. Ici, tout se paie.",
                 give_item(a, credits, 100, "Cent crédits. Je ne fais pas crédit, justement."),
                 [x for x in [testimony(a, False)] if x],
                 "Faites vos jeux.",
                 min_trust=20.0,
                 broken_rewards=[x for x in [testimony(a, True)] if x]),
        ])
        setp(a, "GreetingLines", lines("Doucement, doucement. On peut s'arranger, vous et moi."))
        setp(a, "IdleLines", lines("La banque est fermée pour ce soir."))
        setp(a, "OpenDoorLines", lines("Allez, entrez. On est entre gens de confiance."))
        setp(a, "HostileLines", lines("Vous avez perdu. La maison ne vous parle plus."))
        setp(a, "DetainedLines", lines("Rien ne va plus, hein ?"))
        save(a)
        log("  + DA_Survivor_Roux")


# --------------------------------------------------------------------------------------------
def main():
    for step in (build_items, build_case, build_survivors):
        try:
            step()
        except Exception as exc:  # keep going: every step is independent
            fail("%s failed: %s" % (step.__name__, exc))
    log("Done: %d line(s), %d problem(s)%s." % (len(report), len(failures), " (dry run)" if DRY else ""))
    for f in failures:
        unreal.log_warning("[sabotage] ! " + f)


main()
