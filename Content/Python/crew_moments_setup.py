"""Unreal console: py crew_moments_setup.py [--dry]

Creates the content that goes with the Intercom and CrewMoments plugins, in French:
  - DA_CrewConversations: the crew's scenes during moments (meals, records, keepsakes, sleep),
    with confidences that teach codes, clues and the facts that unmask the Mimic on the intercom;
  - DA_Caller_Nadia, DA_Caller_Bram: how the two lost crewmates answer on the intercom;
  - two records (DA_Record_*) and four keepsakes (DA_Keepsake_*) as items to place in the world.
Never overwrites an existing asset (delete one to have it rebuilt). Summary in the Output Log
(category LogPython). Written without the editor at hand: if a property was renamed, the line
is reported and skipped, the rest goes on.

Assets, in /Game/30-Game_Settings/Data/Crew (items in /Game/30-Game_Settings/Data/Item).
Ids are the Dispatch agent ids (Mara, Ilya, Sofia, Theo, Nadia, Bram) and must match the
CrewRescue roster's CrewId for Nadia and Bram.

Codes told by the crew (set the same on the locks, AccessLock > Code Display):
  Knowledge.Code.Infirmary = 0412 (Sofia, when her photo is given back)
  Knowledge.Code.Armory    = 1907 (Ilya, at a meal)

Then, in the control room level (see retouches-blueprint.md, section "Interphone et moments"):
  - an Intercom Station with Is Console, buttons (answer/hang up, the three questions);
  - Intercom Stations in the rooms (Station Name!), one near each Crew Rescue Site;
  - Crew Moment Spots: mess table (Shared meal), record player (Music), lockers (Give back a
    keepsake), bunks (Let someone sleep, Owner Id);
  - the records and keepsakes as pickups in the ship (cabins, lockers, bodies).
"""
import sys

import game_text
import unreal

DRY = "--dry" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Crew"
ITEM_DIR = "/Game/30-Game_Settings/Data/Item"

report = []


def log(msg):
    unreal.log("[crew-moments] " + msg)
    report.append(msg)


def make_tag(name):
    tag = unreal.GameplayTag()
    try:
        if tag.import_text('(TagName="%s")' % name):
            return tag
    except Exception:
        pass
    log("  ! could not build gameplay tag %s from Python: set it by hand" % name)
    return unreal.GameplayTag()


def tag_container(*names):
    container = unreal.GameplayTagContainer()
    if not names:
        return container
    try:
        if container.import_text("(GameplayTags=(%s))" % ",".join('(TagName="%s")' % n for n in names)):
            return container
    except Exception:
        pass
    log("  ! could not build tag container %s: set it by hand" % ", ".join(names))
    return unreal.GameplayTagContainer()


TEXT_KEYS = {"text", "subtitle", "display_name", "description", "caller_name", "title"}


def set_props(obj, props):
    for key, value in props.items():
        if key in TEXT_KEYS and isinstance(value, str):
            value = game_text.text(value)
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            name = obj.get_class().get_name() if hasattr(obj, "get_class") else type(obj).__name__
            log("  ! %s.%s: %s" % (name, key, exc))


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def make_asset(directory, name, cls):
    path = directory + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s already exists, kept as is" % name)
        return None
    if DRY:
        log("would create %s" % name)
        return None
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, cls, factory)


# --- Scenes -----------------------------------------------------------------------------------

def scene(scene_id, contexts, lines, members=(), teaches=(), needs=(), blocked=(), once=True, priority=0, extra=0.0):
    value = unreal.CrewScene()
    built = []
    for speaker, text in lines:
        line = unreal.CrewSceneLine()
        set_props(line, {"speaker": unreal.Name(speaker or "None"), "text": text})
        built.append(line)
    set_props(value, {
        "scene_id": unreal.Name(scene_id), "contexts": tag_container(*contexts), "lines": built,
        "required_members": [unreal.Name(m) for m in members], "teaches": tag_container(*teaches),
        "required_knowledge": tag_container(*needs), "blocked_by_knowledge": tag_container(*blocked),
        "once": once, "priority": priority, "extra_relief01": extra,
    })
    return value


MEAL = "Moment.Meal"
MUSIC = "Moment.Music"
REST = "Moment.Rest"

SCENES = [
    # --- Meals: the crew talks, the player learns -------------------------------------------
    ("meal_first", [MEAL], [
        ("Theo", "Haricots en conserve, version gala. J'ai mis du poivre, c'est tout ce qui reste de festif."),
        ("Mara", "Ça a le goût de la cale."),
        ("Sofia", "Mangez quand même. Je ne recouds pas les gens qui tombent d'inanition."),
        ("Theo", "Une ration chacun. Pas plus. Je compte les boîtes tous les soirs."),
    ], (), (), (), (), True, 10),
    ("meal_nadia_petrel", [MEAL], [
        ("Mara", "Nadia doit être furieuse, coincée là-haut sans sa navette."),
        ("None", "Sa navette ?"),
        ("Mara", "La Pétrel. Comme l'oiseau que son père dessinait sur ses lettres. Si tu l'appelles « la navette », elle te reprend."),
        ("Mara", "Si un jour elle t'appelle, demande-lui. Elle répondra « la Pétrel » avant même que tu finisses ta question."),
    ], ("Mara",), ("Knowledge.Crew.Nadia.Shuttle",), (), (), True, 6),
    ("meal_bram_song", [MEAL], [
        ("Sofia", "Bram fredonnait toujours en faisant ses rondes. « Les Marées de Titan ». Faux, en plus."),
        ("Ilya", "Il chantait faux exprès, pour que les passagers sourient. Ça marchait."),
        ("Sofia", "S'il est encore vivant, il la fredonne quelque part. Je te le garantis."),
    ], ("Sofia",), ("Knowledge.Crew.Bram.Song",), (), (), True, 6),
    ("meal_ilya_armory", [MEAL], [
        ("Ilya", "L'armurerie de la sécurité. Le casier du fond a un clavier. Dix-neuf zéro sept."),
        ("Mara", "Tu nous le dis seulement maintenant ?"),
        ("Ilya", "Je voulais savoir à qui je le disais. Ne gaspillez rien là-dedans."),
    ], ("Ilya",), ("Knowledge.Code.Armory",), (), (), True, 4),
    ("meal_theo_coldroom", [MEAL], [
        ("Theo", "Il y a une chambre froide de secours sous le pont des cuisines. Porte soudée depuis la révision."),
        ("Mara", "Soudée, ça se découpe."),
        ("Theo", "Si elle n'a pas dégelé, on tient une semaine de plus. Si elle a dégelé... on ne l'ouvre pas."),
    ], ("Theo",), ("Knowledge.Hint.ColdRoom",), (), (), True, 3),
    ("meal_mara_sabotage", [MEAL], [
        ("Mara", "La sous-station B. Le disjoncteur n'a pas sauté tout seul."),
        ("Mara", "Quelqu'un a retiré le fusible. À la main. Il y avait des traces de gants."),
        ("Ilya", "Quelqu'un qui savait où chercher, donc."),
        ("Mara", "Ou quelque chose. Mangez, je ne veux plus en parler."),
    ], ("Mara", "Ilya"), ("Knowledge.Clue.Sabotage.SubstationB",), (), (), True, 2, -0.03),
    ("meal_banter_1", [MEAL], [
        ("Theo", "Vous savez ce que mangeaient les passagers, au gala ? Du homard. Du vrai."),
        ("Ilya", "Et regarde où ça les a menés."),
        ("None", "Ça ne me fait plus envie, tout à coup."),
    ], (), (), (), (), False, 0),
    ("meal_banter_2", [MEAL], [
        ("Mara", "Le recycleur d'air fait un bruit de baleine depuis ce matin."),
        ("Sofia", "Tant que c'est le recycleur."),
        ("None", "...Personne n'a envie de vérifier, hein."),
    ], (), (), (), (), False, 0),
    ("meal_banter_3", [MEAL], [
        ("Sofia", "On devrait faire ça plus souvent. Manger ensemble. Ça ressemble presque à une vie."),
        ("Theo", "Presque. Il manque le pain."),
    ], (), (), (), (), False, 0),
    # --- Records -------------------------------------------------------------------------------
    ("music_generic", [MUSIC], [
        ("None", "Ça fait du bien d'entendre autre chose que les ventilateurs."),
        ("None", "Monte le son. Que ça couvre le reste."),
    ], (), (), (), (), False, 0),
    ("music_jazz_mara", ["Moment.Music.Jazz"], [
        ("Mara", "Mon père réparait des juke-box sur Ganymède. Celui-là, il le mettait le dimanche."),
        ("Mara", "Il disait qu'une machine qui joue de la musique, c'est une machine qui a une âme."),
        ("Ilya", "Et le vaisseau, il a une âme ?"),
        ("Mara", "Le vaisseau, il a faim. C'est différent."),
    ], ("Mara",), (), (), (), True, 5, 0.05),
    ("music_chanson_bram", ["Moment.Music.Chanson"], [
        ("Sofia", "C'est la chanson de Bram..."),
        ("Sofia", "Si on le retrouve, je le laisserai la chanter faux autant qu'il veut."),
    ], ("Sofia",), (), (), (), True, 5),
    # --- Keepsakes -----------------------------------------------------------------------------
    ("keepsake_sofia_photo", ["Moment.Keepsake.SofiaPhoto"], [
        ("Sofia", "Lina... Où est-ce que tu l'as trouvée ? Elle était dans mon casier de l'infirmerie."),
        ("Sofia", "Elle a six ans là-dessus. Elle en a neuf maintenant. Elle m'attend sur Europe."),
        ("Sofia", "L'armoire à pharmacie de l'infirmerie... le code, c'est sa date de naissance. Zéro quatre, douze."),
    ], ("Sofia",), ("Knowledge.Crew.Sofia.Daughter", "Knowledge.Code.Infirmary"), (), (), True, 10),
    ("keepsake_ilya_tags", ["Moment.Keepsake.IlyaTags"], [
        ("Ilya", "Mes plaques. Je les avais laissées sur un corps, pour qu'on sache qui il était. Ce n'était pas moi, finalement."),
        ("Ilya", "Merci. Je dormirai peut-être, cette nuit."),
    ], ("Ilya",), (), (), (), True, 10),
    ("keepsake_theo_notebook", ["Moment.Keepsake.TheoNotebook"], [
        ("Theo", "Mon carnet ! Trente ans de recettes de ma grand-mère..."),
        ("Theo", "Attends. Page douze. J'avais noté une réserve, derrière le four de la boulangerie. Des farines, du sucre. Personne n'y pense jamais."),
    ], ("Theo",), ("Knowledge.Hint.FoodCache",), (), (), True, 10),
    ("keepsake_nadia_figurine", ["Moment.Keepsake.NadiaFigurine"], [
        ("Nadia", "La Pétrel ! La petite... Mon père l'avait taillée dans du bois d'Europe. Il n'y a pas de bois sur Europe, il l'avait fait venir."),
        ("Nadia", "Je la remettrai au tableau de bord. Le jour où on repartira."),
    ], ("Nadia",), (), (), (), True, 10),
    # --- Sleep ---------------------------------------------------------------------------------
    ("rest_mara", [REST], [("Mara", "Si les pompes font un bruit bizarre, réveille-moi. Bizarre comment ? Tu sauras.")], ("Mara",), (), (), (), False, 1),
    ("rest_ilya", [REST], [("Ilya", "Je dors avec une chaussure. Si tu entends l'autre tomber, c'est que je suis déjà debout.")], ("Ilya",), (), (), (), False, 1),
    ("rest_sofia", [REST], [("Sofia", "Deux heures. Si quelqu'un saigne, tu me réveilles. Même si c'est toi.")], ("Sofia",), (), (), (), False, 1),
    ("rest_theo", [REST], [("Theo", "Ne touche pas aux conserves pendant que je dors. Je les ai comptées.")], ("Theo",), (), (), (), False, 1),
    ("rest_generic", [REST], [("None", "Réveille-moi s'il se passe quoi que ce soit. N'importe quoi.")], (), (), (), (), False, 0),
]


# --- Intercom ---------------------------------------------------------------------------------

def intercom_line(text):
    value = unreal.IntercomLine()
    set_props(value, {"subtitle": text})
    return value


CALLERS = [
    ("DA_Caller_Nadia", "Nadia", "Nadia",
     "Ici Nadia... quelqu'un m'entend ? Je suis enfermée. Je n'ose pas faire de bruit.",
     {"Intercom.Question.Who": "Personne. Enfin... j'espère. Il y a eu des pas, tout à l'heure.",
      "Intercom.Question.Personal": "La Pétrel ! Ma navette s'appelle la Pétrel. Viens me chercher, s'il te plaît."},
     "Je t'entends mal... viens, c'est tout."),
    ("DA_Caller_Bram", "Bram", "Bram",
     "C'est Bram, chef steward. Il y a des passagers avec moi... non. Il y en avait.",
     {"Intercom.Question.Who": "Plus personne. Je les avais enfermés pour les protéger. Je ne sais plus où.",
      "Intercom.Question.Personal": "(Il fredonne, faux.) « Les Marées de Titan »... Ça te va, comme preuve ?"},
     "Pardon, la ligne grésille. Répète ?"),
]


# --- Items ------------------------------------------------------------------------------------

RECORDS = [
    ("DA_Record_Jazz", "Disque : Nuit au Belvédère", "Un vinyle de jazz, la pochette tachée de champagne.",
     "Nuit au Belvédère", ["Mara"], "Moment.Music.Jazz"),
    ("DA_Record_Chanson", "Disque : Les Marées de Titan", "Une vieille chanson que tout le personnel connaît par cœur.",
     "Les Marées de Titan", ["Sofia", "Bram"], "Moment.Music.Chanson"),
]

KEEPSAKES = [
    ("DA_Keepsake_PhotoLina", "Photo d'une petite fille", "Au dos : « Lina, 6 ans. Reviens vite, maman. »", "Sofia", "Moment.Keepsake.SofiaPhoto"),
    ("DA_Keepsake_IlyaTags", "Plaques militaires", "Deux plaques sur une chaînette. VARGA, I.", "Ilya", "Moment.Keepsake.IlyaTags"),
    ("DA_Keepsake_TheoNotebook", "Carnet de recettes", "Écriture serrée, taches de gras. Trente ans de cuisine.", "Theo", "Moment.Keepsake.TheoNotebook"),
    ("DA_Keepsake_NadiaFigurine", "Figurine de navette", "Une navette taillée dans le bois. Sur l'aile : « Pétrel ».", "Nadia", "Moment.Keepsake.NadiaFigurine"),
]


def make_item(name, display, description, category, fragment_cls, fragment_props):
    asset = make_asset(ITEM_DIR, name, unreal.ItemDefinition)
    if not asset:
        return
    cls = getattr(unreal, fragment_cls, None)
    if cls is None:
        log("  ! %s missing: %s has no fragment" % (fragment_cls, name))
        return
    fragment = unreal.new_object(cls, outer=asset)
    set_props(fragment, fragment_props)
    set_props(asset, {"display_name": display, "description": description, "categories": tag_container(category),
                      "fragments": [fragment]})
    save(ITEM_DIR + "/" + name)
    log("created %s" % name)


def main():
    for needed in ("CrewConversationSet", "IntercomCallerProfile", "CrewRecordFragment"):
        if getattr(unreal, needed, None) is None:
            log("! %s not found: compile the project with the Intercom and CrewMoments plugins first" % needed)
            return
    if not DRY:
        unreal.EditorAssetLibrary.make_directory(DATA_DIR)

    asset = make_asset(DATA_DIR, "DA_CrewConversations", unreal.CrewConversationSet)
    if asset:
        built = [scene(*entry) for entry in SCENES]
        set_props(asset, {"scenes": built})
        save(DATA_DIR + "/DA_CrewConversations")
        log("created DA_CrewConversations (%d scenes)" % len(built))

    for name, caller_id, display, opening, answers, fallback in CALLERS:
        asset = make_asset(DATA_DIR, name, unreal.IntercomCallerProfile)
        if not asset:
            continue
        set_props(asset, {"caller_id": unreal.Name(caller_id), "caller_name": display,
                          "default_opening": intercom_line(opening), "fallback": intercom_line(fallback)})
        try:
            answer_map = unreal.Map(unreal.GameplayTag, unreal.IntercomLine)
            for tag, text in answers.items():
                answer_map[make_tag(tag)] = intercom_line(text)
            asset.set_editor_property("answers", answer_map)
        except Exception as exc:
            log("  ! %s answers: %s (fill them by hand: %s)" % (name, exc, "; ".join("%s = %s" % kv for kv in answers.items())))
        save(DATA_DIR + "/" + name)
        log("created %s" % name)

    for name, display, description, title, fans, context in RECORDS:
        make_item(name, display, description, "Item.Record", "CrewRecordFragment",
                  {"title": title, "favourite_of": [unreal.Name(f) for f in fans], "scene_context": make_tag(context)})
    for name, display, description, owner, context in KEEPSAKES:
        make_item(name, display, description, "Item.Keepsake", "CrewKeepsakeFragment",
                  {"owner_id": unreal.Name(owner), "scene_context": make_tag(context)})

    log("done (%d lines). Records need their music (Crew Moments: Record > Music). Next: place stations and spots (retouches-blueprint.md)." % len(report))


main()
