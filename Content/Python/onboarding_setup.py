"""Unreal console: py onboarding_setup.py [--dry]

Creates the tutorial of Millionnaires (plugin Onboarding), in French:
  - DA_Speaker_Meridian, DA_Speaker_Mara: who talks on the radio (DialogueSystem);
  - DA_Lesson_*: one lesson per thing to understand (when, proof, hint ladder);
  - DA_Scenario_PremierQuart: the opening hour, beat by beat (wake-up in the dark control room,
    dashboard and map, Mara's first intercom call, Dispatch, first mission, return).
Never overwrites an existing asset (delete one to have it rebuilt). Summary in the Output Log
(category LogPython). Written without the editor at hand: if a property was renamed, the line is
reported and skipped, the rest goes on.

Assets in /Game/30-Game_Settings/Data/Onboarding. Settings are already in Config/DefaultGame.ini
([/Script/Onboarding.OnboardingSettings], [/Script/OnboardingDialogueBridge.OnboardingVoicesSettings]).

What the level must have (see Docs/Onboarding/README.md and retouches-blueprint.md):
  - the player pawn: an Onboarding Player component;
  - anchors (Onboarding Anchor component, a lamp tagged OnboardingHighlight) on the main console,
    the intercom console, the Dispatch table, the map screen, the first locker, the mess table;
  - Onboarding Volumes: in front of the first locker, before the first low passage;
  - an orchestrator event (or level Blueprint) on Event.Onboarding.Cue: "CoupureSalleDeCommandes"
    cuts the control room lights, "PremiereMission" starts the Sous-station B mission.
"""
import sys

import unreal

DRY = "--dry" in sys.argv

DATA_DIR = "/Game/30-Game_Settings/Data/Onboarding"
INPUT_DIR = "/Game/30-Game_Settings/Input/Actions"

report = []


def log(msg):
    unreal.log("[onboarding] " + msg)
    report.append(msg)


# --- Helpers (same as crew_moments_setup.py) ---------------------------------------------------

def make_tag(name):
    tag = unreal.GameplayTag()
    if not name:
        return tag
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


TEXT_KEYS = {"text", "title", "summary", "screen_text", "speaker_name", "subtitle", "caller_name", "display_name"}


def set_props(obj, props):
    for key, value in props.items():
        if key in TEXT_KEYS and isinstance(value, str):
            value = unreal.Text(value)
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:  # a renamed property must not stop the whole setup
            name = obj.get_class().get_name() if hasattr(obj, "get_class") else type(obj).__name__
            log("  ! %s.%s: %s" % (name, key, exc))


def save(path):
    if not DRY:
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def make_asset(name, cls):
    path = DATA_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("%s already exists, kept as is" % name)
        return None
    if DRY:
        log("would create %s" % name)
        return None
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DATA_DIR, cls, factory)


def input_action(name):
    if not name:
        return None
    path = INPUT_DIR + "/" + name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        log("  ! input action %s not found: the hint shows '?' for its key" % path)
        return None
    return unreal.load_asset(path)


# --- Building blocks ---------------------------------------------------------------------------
# The outer of instanced objects (conditions, actions) must be the asset being built.
OUTER = [None]


def new(cls_name, **props):
    cls = getattr(unreal, cls_name, None)
    if cls is None:
        log("  ! %s not found (plugin or bridge disabled?): skipped" % cls_name)
        return None
    obj = unreal.new_object(cls, outer=OUTER[0])
    set_props(obj, props)
    return obj


def line(text, speaker="Meridian", priority=60):
    value = unreal.OnboardingLine()
    set_props(value, {"speaker_id": unreal.Name(speaker), "speaker_name": "MERIDIAN" if speaker == "Meridian" else speaker,
                      "text": text, "priority": priority})
    return value


def no_line():
    return unreal.OnboardingLine()


def on_event(tag, child=False, required=(), name=None):
    value = unreal.OnboardingTrigger()
    set_props(value, {"kind": unreal.OnboardingTriggerKind.EVENT, "event_tag": make_tag(tag), "include_child_tags": child,
                      "required_tags": tag_container(*required)})
    if name:
        set_props(value, {"required_name": unreal.Name(name)})
    return value


def on_input(tag):
    value = unreal.OnboardingTrigger()
    set_props(value, {"kind": unreal.OnboardingTriggerKind.INPUT, "input_tag": make_tag(tag)})
    return value


def on_condition(condition, sustain=0.0):
    value = unreal.OnboardingTrigger()
    set_props(value, {"kind": unreal.OnboardingTriggerKind.CONDITION, "condition": condition, "sustain_seconds": sustain})
    return value


def area(tag, left=False):
    return on_event("Event.Onboarding.Area.Left" if left else "Event.Onboarding.Area.Entered", required=(tag,))


def step(delay, say=None, screen=None, action=None, anchors=(), screen_seconds=0.0, actions=()):
    value = unreal.OnboardingHintStep()
    set_props(value, {"delay_seconds": delay, "line": line(say) if say else no_line(),
                      "highlight_anchors": tag_container(*anchors), "screen_seconds": screen_seconds,
                      "actions": [a for a in actions if a]})
    if screen:
        set_props(value, {"screen_text": screen})
    ia = input_action(action)
    if ia:
        set_props(value, {"input_action": ia})
    return value


def say(text, speaker="Meridian", skipped=False):
    return new("OnboardingAction_Say", line=line(text, speaker), run_when_skipped=skipped)


def cue(name, skipped=True):
    return new("OnboardingAction_PublishEvent", event_tag=make_tag("Event.Onboarding.Cue"), name=unreal.Name(name), run_when_skipped=skipped)


def dark(sustain=0.0):
    return on_condition(new("OnboardingCondition_PlayerInDarkness"), sustain)


def lit(sustain=0.0):
    return on_condition(new("OnboardingCondition_Not", condition=new("OnboardingCondition_PlayerInDarkness")), sustain)


# --- Lessons -----------------------------------------------------------------------------------
# Each entry: asset name, then a function returning the lesson's properties (called once the asset
# exists, so instanced conditions and actions get it as outer).

L = "Onboarding.Lesson."
A = "Onboarding.Anchor."

LESSONS = [
    ("DA_Lesson_Move", lambda: dict(
        lesson_tag=make_tag(L + "Move"), title="Marcher, regarder", priority=10,
        summary="Se déplacer et regarder autour de soi.",
        opens_on_opportunity=False,
        proofs=[on_input("Action.Move")],
        hints=[step(10, say="Vous pouvez marcher, Officier. Rien n'est cassé. Rien chez vous, en tout cas."),
               step(12, screen="Se déplacer : {Key} et la souris", action="IA_Move")],
    )),
    ("DA_Lesson_Flashlight", lambda: dict(
        lesson_tag=make_tag(L + "Flashlight"), title="La lampe", priority=20,
        summary="Dans le noir, allumer sa lampe. Les piles s'usent.",
        opportunities=[dark(2.0)], close_when=[lit(4.0)],
        proofs=[on_event("Event.Flashlight.On")],
        hints=[step(4, say="L'éclairage de la passerelle ne répond plus. Votre lampe est à la ceinture."),
               step(10, screen="Lampe : {Key}", action="IA_ToggleFlashlight")],
        repeat_last_step_seconds=25.0, max_repeats=2,
        acknowledge=line("Gardez-la allumée. Les piles, en revanche, ne se gardent pas."),
        reminder_after_seconds=1800.0, reminder=step(0, screen="Lampe : {Key}", action="IA_ToggleFlashlight", screen_seconds=6.0),
    )),
    ("DA_Lesson_Interact", lambda: dict(
        lesson_tag=make_tag(L + "Interact"), title="Les consoles", priority=10,
        summary="Utiliser ce qui est devant soi : consoles, boutons, portes.",
        opens_on_opportunity=False,
        proofs=[on_input("Action.Interact")],
        hints=[step(2, anchors=(A + "Console.Main",)),
               step(15, screen="Utiliser : {Key}", action="IA_Interact")],
    )),
    ("DA_Lesson_Map", lambda: dict(
        lesson_tag=make_tag(L + "Map"), title="La carte du vaisseau", priority=10,
        summary="L'écran de la salle de commandes montre le vaisseau pont par pont : pannes, équipes, route.",
        opens_on_opportunity=False,
        proofs=[on_event("Event.DeckMap.RoomClicked"), on_event("Event.DeckMap.MarkerClicked")],
        hints=[step(3, say="Voici le vaisseau, pont par pont. Ce qui clignote en rouge, c'est ce qui ne va pas. Il y en a beaucoup.",
                    anchors=(A + "Screen.Map",)),
               step(25, screen="Sélectionnez une salle sur la carte")],
    )),
    ("DA_Lesson_IntercomAnswer", lambda: dict(
        lesson_tag=make_tag(L + "Intercom.Answer"), title="Décrocher l'interphone", priority=30,
        summary="Quand la console d'interphone sonne, quelqu'un appelle d'une salle du vaisseau. Décrocher.",
        opportunities=[on_event("Event.Intercom.Call.Incoming")], close_when=[on_event("Event.Intercom.Call.Missed")],
        ignore_quiet=True,
        proofs=[on_event("Event.Intercom.Call.Answered")],
        hints=[step(2, anchors=(A + "Console.Intercom",)),
               step(8, say="Un appel interne, Officier. La console d'interphone."),
               step(12, screen="Décrocher : bouton vert de la console d'interphone")],
    )),
    ("DA_Lesson_IntercomQuestion", lambda: dict(
        lesson_tag=make_tag(L + "Intercom.Question"), title="Poser une question", priority=25,
        summary="On peut poser des questions à qui appelle. Une voix se copie ; un souvenir, beaucoup moins.",
        prerequisites=tag_container(L + "Intercom.Answer"),
        opportunities=[on_event("Event.Intercom.Call.Answered")], close_when=[on_event("Event.Intercom.Call.Ended")],
        ignore_quiet=True,
        proofs=[on_event("Event.Intercom.Call.Question")],
        hints=[step(10, screen="Poser une question : boutons de la console")],
        # MERIDIAN's remark comes once the call is over (end of the beat "Appel"), not over Mara's answer.
    )),
    ("DA_Lesson_Dispatch", lambda: dict(
        lesson_tag=make_tag(L + "Dispatch"), title="Envoyer l'équipage", priority=15,
        summary="À la table de répartition, envoyer un équipier chercher ce qui manque. Les réserves baissent chaque jour.",
        opportunities=[on_event("Event.Dispatch.Offer.Added")],
        proofs=[on_event("Event.Dispatch.Mission.Accepted")],
        hints=[step(4, say="Les réserves de vivres baissent. L'équipage attend vos ordres à la table de répartition.",
                    anchors=(A + "Console.Dispatch",)),
               step(25, screen="Table de répartition : une mission, un équipier, envoyer")],
        acknowledge=line("Ils partent. Je vous préviendrai s'ils appellent. S'ils peuvent appeler."),
        acknowledge_only_after_hint=False,
    )),
    ("DA_Lesson_Mission", lambda: dict(
        lesson_tag=make_tag(L + "Mission"), title="Partir en mission", priority=15,
        summary="Une panne grave se répare sur place. L'horloge du vaisseau tourne pendant ce temps.",
        opportunities=[on_event("Event.Mission.Started")],
        proofs=[on_event("Event.Mission.LeftStartArea")],
        hints=[step(5, say="La route est sur la carte. Je ne peux pas vous accompagner. Seulement vous parler."),
               step(40, screen="Suivez la route affichée sur l'écran de la carte", anchors=(A + "Screen.Map",))],
    )),
    ("DA_Lesson_Loot", lambda: dict(
        lesson_tag=make_tag(L + "Loot"), title="Fouiller", priority=10,
        summary="Casiers, armoires, corps : on y trouve piles, rations, munitions, codes.",
        opportunities=[area("Onboarding.Area.Locker.First")], close_when=[area("Onboarding.Area.Locker.First", left=True)],
        proofs=[on_event("Event.Loot.Opened")],
        hints=[step(3, anchors=(A + "Locker.First",)),
               step(12, say="Les casiers du personnel ne sont pas verrouillés. En principe."),
               step(15, screen="Fouiller : {Key}", action="IA_Interact")],
    )),
    ("DA_Lesson_Inventory", lambda: dict(
        lesson_tag=make_tag(L + "Inventory"), title="L'inventaire", priority=5,
        summary="Ce qu'on porte, et la place qu'il reste.",
        opportunities=[on_event("Event.Loot.Taken")],
        proofs=[on_input("Action.Inventory.Open")],
        hints=[step(20, screen="Inventaire : {Key}", action="IA_Inventory", screen_seconds=8.0)],
    )),
    ("DA_Lesson_Codes", lambda: dict(
        lesson_tag=make_tag(L + "Codes"), title="Les codes", priority=10,
        summary="Les portes et casiers à code s'ouvrent avec ce qu'on apprend : documents, équipage, interphone. Forcer fait du bruit.",
        opportunities=[on_event("Event.Access.Denied")], struggles=[on_event("Event.Access.Denied")],
        proofs=[on_event("Event.Access.Unlocked")],
        hints=[step(3, say="Verrouillé. Les codes ne sont écrits nulle part. Sauf dans la tête de l'équipage. Et dans les poches des morts."),
               step(40, screen="Un code s'apprend : documents, équipage, interphone. Forcer fait du bruit.", screen_seconds=10.0)],
    )),
    ("DA_Lesson_Crouch", lambda: dict(
        lesson_tag=make_tag(L + "Crouch"), title="Passer en dessous", priority=10,
        summary="S'accroupir pour passer sous les conduites et dans les gaines.",
        opportunities=[area("Onboarding.Area.LowPassage")], close_when=[area("Onboarding.Area.LowPassage", left=True)],
        proofs=[on_input("Action.Crouch")],
        hints=[step(6, screen="S'accroupir : {Key} (maintenir)", action="IA_Crouch")],
    )),
    ("DA_Lesson_CreatureLight", lambda: dict(
        lesson_tag=make_tag(L + "Creature.Light"), title="La lumière les fige", priority=50,
        summary="La créature se fige tant que la lumière la touche. La lampe a ses limites.",
        opportunities=[on_event("Event.Threat.Seen")], close_when=[on_event("Event.Threat.Lost")],
        struggles=[on_event("Event.Threat.Attack")], ignore_quiet=True,
        proofs=[on_event("Event.Threat.Frozen")],
        hints=[step(1.5, say="Ne courez pas. Il n'aime pas la lumière. Éclairez-le."),
               step(6, screen="Braquez la lampe sur la créature", screen_seconds=6.0)],
        acknowledge=line("Il ne bouge plus tant que la lumière le touche. Ça ne dure pas. Les piles non plus."),
        acknowledge_only_after_hint=False,
    )),
    ("DA_Lesson_CreatureHide", lambda: dict(
        lesson_tag=make_tag(L + "Creature.Hide"), title="Celui qui se cache", priority=40,
        summary="Une autre chose se cache quand on la regarde et revient dans l'ombre, derrière.",
        opportunities=[on_event("Event.Threat.Reappeared")], ignore_quiet=True,
        proofs=[on_event("Event.Threat.Lost")],
        hints=[step(2, say="Celui-là se cache quand on le regarde. Ne lui tournez pas le dos dans le noir.")],
    )),
    ("DA_Lesson_Food", lambda: dict(
        lesson_tag=make_tag(L + "Food"), title="Manger", priority=10,
        summary="La faim affaiblit. Les rations se mangent depuis l'inventaire.",
        opportunities=[on_event("Event.Need.StageChanged")],
        proofs=[on_input("Action.Use.Food")],
        hints=[step(5, say="Votre glycémie baisse, Officier. Mangez quelque chose. Je ne peux pas le faire pour vous."),
               step(30, screen="Manger : {Key}", action="IA_UseFood", screen_seconds=8.0)],
    )),
    ("DA_Lesson_CrewRelay", lambda: dict(
        lesson_tag=make_tag(L + "CrewRelay"), title="Prendre le relais", priority=60,
        summary="Mort en mission : un autre équipier reprend. Le corps garde son équipement ; ramené à l'infirmerie, l'équipier est sauvé.",
        opportunities=[on_event("Event.Crew.Relay")], ignore_quiet=True,
        proofs=[on_event("Event.Crew.MemberRecovered")],
        hints=[step(3, say="Le signal vital de l'Officier s'est éteint. Vous prenez le relais. Le corps est là où il est tombé, avec tout ce qu'il portait. L'infirmerie peut encore le sauver, si vous le ramenez."),
               step(45, screen="Retrouvez le corps (carte), fouillez-le, ramenez-le à l'infirmerie", screen_seconds=10.0)],
    )),
    ("DA_Lesson_Return", lambda: dict(
        lesson_tag=make_tag(L + "Return"), title="Le chemin du retour", priority=20,
        summary="Une réparation ouvre souvent un raccourci vers la salle de commandes. Il reste ouvert.",
        opportunities=[on_event("Event.Mission.Returning")],
        proofs=[on_event("Event.Mission.Succeeded")],
        hints=[step(2, say="Réparation confirmée. Une porte de service vient de se déverrouiller sur votre route. Elle restera ouverte.")],
    )),
    ("DA_Lesson_Moments", lambda: dict(
        lesson_tag=make_tag(L + "Moments"), title="Le moral de l'équipage", priority=5,
        summary="Un repas partagé, un disque, un souvenir rendu : le moral se soigne aussi.",
        opportunities=[on_event("Event.Mission.Succeeded")],
        proofs=[on_event("Event.Morale.Moment")],
        hints=[step(20, say="L'équipage n'a rien mangé de chaud depuis l'incident. Le moral, ça se soigne aussi.", anchors=(A + "Mess",)),
               step(60, screen="Partagez un repas à la table du mess")],
    )),
    # --- Added at integration (2026-12-10): systems that had no lesson yet ---------------------
    ("DA_Lesson_Battery", lambda: dict(
        lesson_tag=make_tag(L + "Battery"), title="Les piles", priority=30,
        summary="La lampe faiblit puis s'éteint. Une pile trouvée dans un casier la recharge.",
        opportunities=[on_event("Event.Flashlight.BatteryLow")], ignore_quiet=True,
        proofs=[on_event("Event.Flashlight.Recharged")], close_when=[on_event("Event.Flashlight.Recharged")],
        hints=[step(2, say="Votre lampe faiblit, Officier. Les casiers de service gardent parfois des piles."),
               step(25, screen="Utiliser une pile : inventaire ({Key})", action="IA_Inventory", screen_seconds=8.0)],
        acknowledge=line("Lumière rétablie. Comptez vos piles comme vous comptez vos pas."),
    )),
    ("DA_Lesson_Ladder", lambda: dict(
        lesson_tag=make_tag(L + "Ladder"), title="Les échelles", priority=15,
        summary="Les échelles et les puits relient les ponts quand les ascenseurs sont morts.",
        opportunities=[area("Onboarding.Area.Ladder")], close_when=[area("Onboarding.Area.Ladder", left=True)],
        proofs=[on_event("Event.Traversal.Started", name="Ladder")],
        hints=[step(5, say="L'ascenseur ne répondra pas. L'échelle de service, si."),
               step(12, screen="Prendre l'échelle : {Key}", action="IA_Interact")],
    )),
    ("DA_Lesson_ZeroG", lambda: dict(
        lesson_tag=make_tag(L + "ZeroG"), title="Sans gravité", priority=45,
        summary="Quand la gravité lâche, on flotte : se pousser contre les parois, s'agripper, petits jets.",
        opportunities=[on_event("Event.Gravity.Lost")], ignore_quiet=True,
        close_when=[on_event("Event.Gravity.Restored")],
        proofs=[on_input("Action.Jump")],
        hints=[step(2, say="Générateur de gravité hors ligne dans votre section. Poussez-vous contre les parois. Doucement."),
               step(10, screen="Se propulser : {Key} contre une paroi", action="IA_Jump", screen_seconds=8.0)],
        acknowledge=line("Voilà. Et quand la gravité revient, elle revient d'un coup. Gardez une main sur quelque chose."),
    )),
    ("DA_Lesson_Bulkhead", lambda: dict(
        lesson_tag=make_tag(L + "Bulkhead"), title="Les portes de cloison", priority=25,
        summary="Une alerte scelle les cloisons. La manivelle les rouvre, mais elle fait du bruit.",
        opportunities=[on_event("Event.Passage.Sealed")],
        proofs=[on_event("Event.Passage.Cranking")],
        hints=[step(4, say="Les cloisons se sont scellées. Il y a une manivelle de secours. Elle s'entend de loin.")],
    )),
    ("DA_Lesson_Workbench", lambda: dict(
        lesson_tag=make_tag(L + "Workbench"), title="L'établi", priority=10,
        summary="Les matériaux ramenés améliorent la lampe et les armes à l'établi.",
        opportunities=[on_event("Event.Upgrade.WorkbenchOpened")],
        proofs=[on_event("Event.Upgrade.Purchased"), on_event("Event.Upgrade.Crafted")],
        close_when=[on_event("Event.Upgrade.WorkbenchClosed")],
        hints=[step(8, say="Ce que vous ramenez ne sert à rien dans un sac. Ici, ça devient une lampe qui dure ou un chargeur plus gros.")],
    )),
    ("DA_Lesson_Survivors", lambda: dict(
        lesson_tag=make_tag(L + "Survivors"), title="Les survivants", priority=35,
        summary="Des passagers barricadés marchandent : argent, informations. Ils mentent parfois.",
        opportunities=[on_event("Event.Survivor.Met")],
        proofs=[on_event("Event.Survivor.DealDone")],
        hints=[step(3, say="Quelqu'un derrière cette porte. Écoutez ce qu'il propose. Et ne le croyez pas sur parole.")],
    )),
    ("DA_Lesson_Sabotage", lambda: dict(
        lesson_tag=make_tag(L + "Sabotage"), title="Ce n'est pas un accident", priority=35,
        summary="Certaines pannes sont des sabotages. Les indices révèlent des traits du coupable, à reporter au tableau.",
        opportunities=[on_event("Event.Sabotage.Revealed")],
        proofs=[on_event("Event.Sabotage.Testimony"), on_event("Event.Sabotage.Solved")],
        hints=[step(4, say="Cette panne n'a rien d'accidentel. Regardez ce qu'on a laissé derrière soi. Le tableau d'enquête est en salle de commandes.")],
    )),
]


# --- Scenario ----------------------------------------------------------------------------------

def beat(beat_id, title, lessons=(), started=(), completed=(), complete_when=(), wait=True, min_s=0.0, max_s=0.0, delay_after=0.0):
    value = unreal.OnboardingBeat()
    set_props(value, {"beat_id": unreal.Name(beat_id), "title": title, "lessons": tag_container(*[L + l for l in lessons]),
                      "on_started": [a for a in started if a], "on_completed": [a for a in completed if a],
                      "complete_when": list(complete_when), "wait_for_lessons": wait,
                      "min_seconds": min_s, "max_seconds": max_s, "delay_after": delay_after})
    return value


def intercom_line(text):
    value = unreal.IntercomLine()
    set_props(value, {"subtitle": text})
    return value


def mara_call():
    action = new("OnboardingAction_IntercomCall", caller_id=unreal.Name("Mara"), caller_name="Mara",
                 opening=intercom_line("Passerelle ? C'est Mara, aux machines. Enfin, à ce qu'il en reste. Il y a quelqu'un ?"),
                 attempts=4, origin_anchor=make_tag(A + "Console.Intercom"))
    if action is None:
        return None
    answers = {
        "Intercom.Question.Who": "Ilya et Theo, avec moi. Sofia est restée à l'infirmerie, elle ne répond plus depuis une heure.",
        "Intercom.Question.Where": "Salle des machines, pont technique. La porte du sas est bloquée, on passe par les gaines.",
        "Intercom.Question.Personal": "Une preuve que c'est moi ? Trois soirs de suite aux cartes, avant l'incident. Tu me dois une bouteille.",
    }
    try:
        answer_map = unreal.Map(unreal.GameplayTag, unreal.IntercomLine)
        for tag, text in answers.items():
            answer_map[make_tag(tag)] = intercom_line(text)
        action.set_editor_property("answers", answer_map)
    except Exception as exc:
        log("  ! Mara's answers: %s (fill them by hand: %s)" % (exc, "; ".join("%s = %s" % kv for kv in answers.items())))
    return action


def scenario_beats():
    return [
        beat("Reveil", "Réveil", lessons=("Move",), min_s=8.0, max_s=90.0, started=(
            say("Officier ? Ici MERIDIAN. Vous avez perdu connaissance quatre heures. Le vaisseau aussi, d'une certaine façon."),)),
        beat("Noir", "Le noir", lessons=("Flashlight",), max_s=150.0, delay_after=2.0, started=(
            cue("CoupureSalleDeCommandes"),)),
        beat("Tableau", "Le tableau de bord", lessons=("Interact", "Map"), max_s=240.0, delay_after=4.0, started=(
            say("Le tableau de bord est le seul œil qui me reste sur les ponts inférieurs. Prêtez-le-moi."),)),
        beat("Appel", "Le premier appel", lessons=("Intercom.Answer", "Intercom.Question"), max_s=240.0, delay_after=3.0,
             complete_when=(on_event("Event.Intercom.Call.Ended"), on_event("Event.Intercom.Call.Missed")),
             started=(mara_call(),),
             completed=(say("Retenez ce qu'ils vous disent. Une voix, ça se copie. Un souvenir, beaucoup moins."),)),
        beat("Repartition", "Envoyer l'équipage", lessons=("Dispatch",), max_s=300.0, delay_after=5.0, started=(
            cue("PremieresOffres"),)),
        beat("Sortie", "La sous-station B", lessons=("Mission",), max_s=600.0,
             complete_when=(on_event("Event.Mission.LeftStartArea"),), started=(
            say("La sous-station B ne répond plus. Sans elle, le pont technique s'éteint. Et l'air avec. Il faut quelqu'un sur place. Vous."),
            cue("PremiereMission"),)),
        beat("Terrain", "Sur le terrain", wait=False,
             complete_when=(on_event("Event.Mission.Succeeded"), on_event("Event.Mission.Failed"), on_event("Event.Mission.Aborted"))),
        beat("Retour", "Le retour", lessons=("Moments",), max_s=900.0, started=(
            say("Vous êtes revenu. Je l'avais calculé à soixante et un pour cent. Je suis content de m'être trompé."),)),
    ]


# --- Main --------------------------------------------------------------------------------------

def main():
    for needed in ("OnboardingLesson", "OnboardingScenario", "DialogueSpeaker"):
        if getattr(unreal, needed, None) is None:
            log("! %s not found: compile the project with the Onboarding and DialogueSystem plugins first" % needed)
            return
    if not DRY:
        unreal.EditorAssetLibrary.make_directory(DATA_DIR)

    for name, display, color in (("DA_Speaker_Meridian", "MERIDIAN", unreal.LinearColor(0.55, 0.8, 1.0, 1.0)),
                                 ("DA_Speaker_Mara", "Mara", unreal.LinearColor(1.0, 0.75, 0.45, 1.0))):
        asset = make_asset(name, unreal.DialogueSpeaker)
        if asset:
            set_props(asset, {"display_name": display, "name_color": color})
            save(DATA_DIR + "/" + name)
            log("created %s" % name)

    for name, build in LESSONS:
        asset = make_asset(name, unreal.OnboardingLesson)
        if not asset:
            continue
        OUTER[0] = asset
        set_props(asset, build())
        save(DATA_DIR + "/" + name)
        log("created %s" % name)

    asset = make_asset("DA_Scenario_PremierQuart", unreal.OnboardingScenario)
    if asset:
        OUTER[0] = asset
        beats = scenario_beats()
        set_props(asset, {"scenario_id": unreal.Name("PremierQuart"), "title": "Premier quart", "beats": beats})
        save(DATA_DIR + "/DA_Scenario_PremierQuart")
        log("created DA_Scenario_PremierQuart (%d beats)" % len(beats))

    problems = [r for r in report if r.strip().startswith("!")]
    log("done: %d line(s), %d problem(s). Next: anchors, volumes and the two cues in the level (Docs/Onboarding/README.md)." % (len(report), len(problems)))


main()
