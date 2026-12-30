"""Every lesson of the game.

Order of help: nothing (the player finds out alone), then a voice, then something that blinks, then a discreet
text. Where the crew already comments an event (Docs/Voix), MERIDIAN keeps quiet and only the late text stays.
MERIDIAN says "vous" and never "Officier" here: after a death the player is someone else. 150 characters per
line at most.

  id        Onboarding.Lesson.<id>, asset DA_Lesson_<id without dots>
  guide     what the terminal keeps, page « Consignes » (None = not worth a page); key = its {Key}
  after     lessons to learn first
  when      the right moment         close  the moment is over         stuck  next hint now
  hold      the wrong moment         lasts  seconds an event in `when` still counts after a wrong moment
  proof     the player got it        fresh  only what happens once the lesson is open counts
  urgent    speaks during and right after an attack
  alone     False: only the scenario opens it
"""
from .words import (A, AWAY, DARK, IF_STUCK, LAMP_OFF, WATCHED, area, area_left, before, event, hint, hurt, no,
                    pressed, when)

LIGHTBOUND = "Creature.Archetype.Lightbound"
LISTENER = "Creature.Archetype.Listener"
BACK_HOME = event("Event.Mission.Succeeded")
CHOICE_TIME = before("Suite")       # held until the player has seen the whole loop once


def lesson(id, title, guide, when, proof, hints, order=0, key=None, priority=10, after=(), close=(), stuck=(), hold=(),
           lasts=0.0, fresh=False, urgent=False, alone=True, repeat=(0.0, 0), ack=None, ack_always=False, reminder=None):
    return dict(id=id, title=title, guide=guide, order=order, key=key, priority=priority, after=list(after), when=list(when),
                close=list(close), stuck=list(stuck), hold=list(hold), lasts=lasts, proof=list(proof), fresh=fresh, urgent=urgent,
                alone=alone, hints=list(hints), repeat=repeat, ack=ack, ack_always=ack_always, reminder=reminder)


LESSONS = [
    # ---- Waking up -------------------------------------------------------------------------------------------
    lesson("Move", "Marcher", None, when=(), alone=False, proof=(pressed("Action.Move"),), hints=(
        hint(9, say="Vous pouvez marcher. Rien n'est cassé. Rien chez vous, en tout cas."),
        hint(10, screen="Avancer : {Key}", key="IA_Move"))),

    lesson("Flashlight", "La lampe",
           "Lampe : {Key}. Elle éclaire, elle tient certaines choses à distance, et elle use ses piles. Dans une salle éclairée, éteignez-la.",
           order=30, key="IA_ToggleFlashlight", priority=20,
           when=(when(DARK, 2.0),), close=(when(no(DARK), 4.0),), hold=(WATCHED,),
           proof=(event("Event.Flashlight.On"),), repeat=(25.0, 2), hints=(
               hint(4, say="L'éclairage ne répond plus. Votre lampe est à la ceinture."),
               hint(10, screen="Lampe : {Key}", key="IA_ToggleFlashlight")),
           ack="Gardez-la allumée. Les piles, en revanche, ne se gardent pas.",
           reminder=(1800.0, hint(0, screen="Lampe : {Key}", key="IA_ToggleFlashlight", seconds=6))),

    # ---- The control room ------------------------------------------------------------------------------------
    lesson("Intercom.Answer", "L'interphone",
           "La console d'interphone clignote quand quelqu'un appelle d'une salle du vaisseau. Le bouton vert décroche.",
           order=14, priority=30, urgent=True,
           when=(event("Event.Intercom.Call.Incoming"),), close=(event("Event.Intercom.Call.Missed"),), hold=(AWAY,),
           proof=(event("Event.Intercom.Call.Answered"),), hints=(
               hint(2, show=(A + "Console.Intercom",)),
               hint(8, say="Un appel interne. La console d'interphone, celle qui clignote."),
               hint(12, screen="Décrocher : bouton vert de la console d'interphone"))),

    lesson("Intercom.Question", "Poser une question",
           "On peut questionner qui appelle. Une voix, ça se copie. Un souvenir, beaucoup moins.",
           order=15, priority=25, urgent=True, after=("Intercom.Answer",),
           when=(event("Event.Intercom.Call.Answered"),), close=(event("Event.Intercom.Call.Ended"),),
           proof=(event("Event.Intercom.Call.Question"),), hints=(
               hint(10, screen="Poser une question : boutons de la console"),)),

    lesson("Dashboard", "Le tableau de bord",
           "Le terminal montre ce qui lâche, où, et depuis combien de temps. Rien n'attend : une panne laissée là s'aggrave.",
           order=10, priority=25,
           when=(event("Event.Mission.Offered"),), hold=(AWAY, before("Tableau")), lasts=900,
           proof=(event("Event.Terminal.Opened"),), repeat=(60.0, 1), hints=(
               hint(9, say="Le tableau de bord sait ce qui lâche, où, et depuis quand. Ouvrez-le.", show=(A + "Console.Main",)),
               hint(20, screen="Utiliser le terminal : {Key}", key="IA_Interact"))),

    lesson("Map", "La carte du vaisseau",
           "L'écran de la carte montre le vaisseau pont par pont : pannes en rouge, équipes, raccourcis, et la route de la mission en cours.",
           order=11, priority=8, after=("Dashboard",),
           when=(event("Event.Mission.Started"),), close=(event("Event.Mission.LeftStartArea"),), hold=(AWAY, before("Sortie")), lasts=600,
           proof=(event("Event.DeckMap.RoomClicked"), event("Event.DeckMap.MarkerClicked")), hints=(
               hint(40, screen="La route est sur l'écran de la carte", show=(A + "Screen.Map",), seconds=8),)),

    # ---- Out there -------------------------------------------------------------------------------------------
    lesson("Mission", "Partir réparer",
           "Une panne grave se répare sur place. L'horloge du vaisseau tourne pendant le trajet. On peut rentrer sans avoir réparé.",
           order=20, priority=15,
           when=(event("Event.Mission.Started"),), close=(event("Event.Mission.Aborted"), event("Event.Mission.Lost")),
           hold=(before("Sortie"),), lasts=600,
           proof=(event("Event.Mission.LeftStartArea"),), repeat=(150.0, 2), hints=(
               hint(3, say="Il faut quelqu'un sur place. Vous. La carte connaît la route, et je reste dans votre oreille."),
               hint(60, screen="Quittez la salle de commandes et suivez la route de la carte", seconds=10))),

    lesson("Hud", "Se vérifier",
           "Ce qui compte apparaît quand ça change, puis s'efface. Tout revoir, vie, piles, munitions et objectif : {HudKey}.",
           order=22, priority=4,
           when=(event("Event.Mission.LeftStartArea"),), close=(event("Event.Repair.Started"), event("Event.Mission.Returning")),
           proof=(event("Event.PlayerHUD.Checked"),), hints=(
               hint(35, screen="Vie, piles, objectif : {HudKey}", seconds=7),)),

    lesson("Loot", "Fouiller",
           "Casiers, armoires et corps cachent piles, vivres, pièces et codes. Une salle fouillée le reste.",
           order=23,
           when=(area("Locker.First"),), close=(area_left("Locker.First"),),
           proof=(event("Event.Loot.Opened"),), hints=(
               hint(3, show=(A + "Locker.First",)),
               hint(9, say="Les casiers du personnel ne sont pas verrouillés. En principe."),
               hint(12, screen="Fouiller : {Key}", key="IA_Interact"))),

    lesson("Inventory", "Ce qu'on porte",
           "Sac : {Key}. On y utilise, on y équipe, on y pose. La place est comptée. Ce qui nourrit ou arme l'équipage se dépose au terminal.",
           order=24, key="IA_Inventory", priority=5,
           when=(event("Event.Loot.Taken"),), proof=(pressed("Action.Inventory.Open"),), hints=(
               hint(20, screen="Sac : {Key}", key="IA_Inventory", seconds=8),)),

    lesson("Codes", "Les codes",
           "Un code s'apprend : documents, équipage, interphone, poches des morts. Forcer une porte s'entend de loin.",
           order=25,
           when=(event("Event.Access.Denied"),), stuck=(event("Event.Access.Denied"),), proof=(event("Event.Access.Unlocked"),), hints=(
               hint(3, say="Verrouillé. Les codes sont dans la tête de l'équipage. Et dans les poches des morts."),
               hint(40, screen="Un code s'apprend : documents, équipage, interphone", seconds=10))),

    lesson("Crouch", "Passer en dessous",
           "S'accroupir : {Key}. Pour les gaines et les conduites, et pour qu'on vous entende moins.",
           order=26, key="IA_Crouch",
           when=(area("LowPassage"),), close=(area_left("LowPassage"),), proof=(pressed("Action.Crouch"),), hints=(
               hint(6, screen="S'accroupir : {Key}", key="IA_Crouch"),)),

    lesson("Ladder", "Les échelles",
           "Les échelles et les puits relient les ponts quand les ascenseurs sont morts.",
           order=27, priority=15,
           when=(area("Ladder"),), close=(area_left("Ladder"),), proof=(event("Event.Traversal.Started", name="Ladder"),), hints=(
               hint(5, say="L'ascenseur ne répondra pas. L'échelle de service, si."),
               hint(12, screen="Prendre l'échelle : {Key}", key="IA_Interact"))),

    lesson("Repair", "Réparer",
           "Une réparation prend du temps et s'entend. On peut lâcher, se cacher, reprendre : le travail fait est gardé. Sans pièces, on bricole parfois.",
           order=21, priority=25,
           when=(event("Event.Repair.Started"),), stuck=(event("Event.Repair.Paused"),),
           close=(event("Event.Mission.Succeeded"), event("Event.Mission.Failed"), event("Event.Mission.Aborted")),
           proof=(event("Event.Repair.Done"), event("Event.Repair.Makeshift")), hints=(
               hint(1, screen="Restez à portée jusqu'au bout. {Key} pour lâcher", key="IA_Interact", seconds=8),
               hint(IF_STUCK, say="Le travail fait est gardé. Cachez-vous s'il le faut, puis reprenez."))),

    lesson("Return", "Rentrer",
           "Une réparation compte une fois de retour en salle de commandes. C'est là que la prime tombe et que l'équipage vous attend.",
           order=28, priority=20,
           when=(event("Event.Mission.Returning"),), close=(event("Event.Mission.Failed"), event("Event.Mission.Aborted")),
           proof=(BACK_HOME,), hints=(
               hint(20, say="Reste à rentrer. La carte montre le chemin, et ce qui aimait le noir l'a remarqué aussi."),
               hint(90, screen="Revenez à la salle de commandes", seconds=8))),

    lesson("Run", "Courir",
           "Courir : {Key}. Ça fatigue, et ça s'entend.",
           order=29, key="IA_Run", priority=3,
           when=(event("Event.Mission.Returning"),), close=(BACK_HOME,), proof=(pressed("Action.Sprint"),), hints=(
               hint(45, screen="Courir : {Key}", key="IA_Run", seconds=6),)),

    # ---- Back home -------------------------------------------------------------------------------------------
    lesson("Pause", "Sauvegarder",
           "Sauvegarder, changer les touches ou couper ces conseils : {MenuKey}. Une panne en cours ne vous attendra pas pour autant.",
           order=16, priority=6,
           when=(BACK_HOME,), hold=(AWAY,), lasts=900, proof=(event("Event.PauseMenu.PageShown", name="Main"),), hints=(
               hint(22, screen="Sauvegarder, régler le jeu : {MenuKey}", seconds=8),)),

    lesson("Dispatch", "Envoyer l'équipage",
           "Page « Équipage et expéditions » : ouvrir une fiche, choisir qui part et avec quoi. Les réserves baissent chaque jour. Ceux qui partent risquent leur peau.",
           order=12, priority=15,
           when=(event("Event.Dispatch.Offer.Added"),), hold=(AWAY, before("Equipage")), lasts=900,
           proof=(event("Event.Dispatch.Mission.Accepted"),), hints=(
               hint(4, say="Les vivres baissent. L'équipage attend un ordre. Tout part du tableau de bord.", show=(A + "Console.Main",)),
               hint(30, screen="Terminal : Équipage et expéditions, puis Envoyer une équipe", seconds=15)),
           ack="Ils partent. Je vous préviendrai s'ils appellent. S'ils peuvent appeler.", ack_always=True),

    lesson("Choice", "Y aller, ou envoyer",
           "Chaque panne se règle de deux façons : y aller soi-même, ou envoyer une équipe. Deux pannes à la fois, et il faut choisir.",
           order=13, priority=14, after=("Dashboard",), fresh=True,
           when=(event("Event.Mission.Offered"),), close=(BACK_HOME,), hold=(AWAY, CHOICE_TIME), lasts=900,
           proof=(event("Event.Dispatch.Mission.Accepted"), event("Event.Mission.LeftStartArea")), hints=(
               hint(9, say="Cette panne, vous pouvez y aller. Vous pouvez aussi envoyer quelqu'un, et vivre avec.",
                    show=(A + "Console.Main",)),
               hint(45, screen="Terminal : partir soi-même, ou ouvrir la fiche Équipage", seconds=12))),

    lesson("Reports", "Les comptes rendus",
           "Une équipe rentrée laisse un compte rendu au terminal : ce qu'elle rapporte, et dans quel état elle est.",
           order=40, priority=6, fresh=True, after=("Dispatch",),
           when=(event("Event.Dispatch.Mission.Completed"), event("Event.Dispatch.Mission.Failed")), hold=(AWAY,), lasts=900,
           proof=(event("Event.Terminal.Opened"),), hints=(
               hint(20, say="Une équipe est rentrée. Son compte rendu est au tableau de bord.", show=(A + "Console.Main",)),)),

    lesson("Stores", "Les réserves",
           "Ce que vous rapportez ne nourrit et n'arme l'équipage qu'une fois déposé : terminal, Équipage et expéditions, Déposer.",
           order=41, priority=6, after=("Dispatch",),
           when=(event("Event.Dispatch.Supply.Low"), event("Event.Dispatch.Supply.Out")), hold=(AWAY,), lasts=900,
           proof=(event("Event.Dispatch.Supply.Deposited"),), hints=(
               hint(25, say="Vos poches ne nourrissent que vous. Déposez au terminal ce que vous rapportez, et tout le monde mange."),
               hint(30, screen="Terminal : Équipage et expéditions, puis Déposer ce que je porte", seconds=8))),

    lesson("Rations", "Les rations",
           "Page « Vivres et serres » : rations pleines, réduites ou de survie. Moins manger fait durer, et use le moral et les gestes.",
           order=42, priority=6,
           when=(event("Event.Provisions.CrewHungry"),), hold=(AWAY,), lasts=900, proof=(event("Event.Provisions.RationsChanged"),), hints=(
               hint(40, screen="Terminal : Vivres et serres, puis Décider des rations", seconds=8),)),

    lesson("Farm", "La serre",
           "La serre est à l'arrêt, pas morte. Relancée, elle nourrit le bord. Il lui faut du courant, de l'eau et de l'engrais.",
           order=43, priority=6, after=("Stores",),
           when=(event("Event.Dispatch.Supply.Low"), event("Event.Dispatch.Supply.Out")), hold=(AWAY,), lasts=900,
           proof=(event("Event.Hydroponics.Started"),), hints=(
               hint(30, say="La serre est à l'arrêt, pas morte. Quelqu'un peut la relancer. Vous, ou une équipe."),)),

    lesson("Moments", "Le moral",
           "Un repas partagé, un disque, un souvenir rendu : le moral se soigne aussi, et une équipe qui va bien revient plus souvent.",
           order=44, priority=5,
           when=(BACK_HOME,), hold=(AWAY, CHOICE_TIME), lasts=1800, proof=(event("Event.Morale.Moment"),), hints=(
               hint(60, say="L'équipage n'a rien mangé de chaud depuis l'incident. Le moral, ça se soigne aussi.", show=(A + "Mess",)),
               hint(60, screen="Partagez un repas à la table du mess", seconds=8))),

    lesson("Workbench", "L'établi",
           "L'établi change la ferraille en lampe qui dure, en chargeur plus gros, en arme qui tire encore. Une arme de trop s'y démonte.",
           order=45, priority=7,
           when=(BACK_HOME, event("Event.Upgrade.WorkbenchOpened")), hold=(AWAY, CHOICE_TIME), lasts=1800,
           proof=(event("Event.Upgrade.Purchased"), event("Event.Upgrade.Crafted"), event("Event.Weapon.Repaired")), hints=(
               hint(25, say="Ce que vous ramenez ne sert à rien dans un sac. L'établi, lui, sait quoi en faire.", show=(A + "Workbench",)),)),

    lesson("Story", "Le dossier de bord",
           "Ce qu'on trouve s'écrit au dossier de bord. Deux fragments qui se répondent, et l'on comprend quelque chose.",
           order=46, priority=5,
           when=(event("Event.Story.FragmentFound"),), hold=(AWAY,), lasts=1800, proof=(event("Event.Story.Deduced"),), hints=(
               hint(30, say="Ce que vous avez trouvé est au dossier de bord. Il faut deux morceaux pour faire une vérité. Au moins."),)),

    # ---- What lives there ------------------------------------------------------------------------------------
    lesson("Creature.Light", "Ceux que la lumière fige",
           "Certains se figent tant que la lumière les touche. Reculez sans les quitter des yeux. La lampe, elle, se vide.",
           order=31, priority=50, urgent=True,
           when=(event("Event.Threat.Seen", LIGHTBOUND),), close=(event("Event.Threat.Lost", LIGHTBOUND),),
           stuck=(event("Event.Threat.Attack", LIGHTBOUND),), proof=(event("Event.Threat.Frozen"),), hints=(
               hint(1.5, say="Ne courez pas. Il n'aime pas la lumière. Éclairez-le."),
               hint(6, screen="Braquez la lampe sur la créature", seconds=6)),
           ack="Il ne bouge plus tant que la lumière le touche. Ça ne dure pas. Les piles non plus.", ack_always=True),

    lesson("Creature.Hide", "Celui qui se cache",
           "L'un d'eux se cache quand on le regarde, et revient dans l'ombre, derrière. Dos au mur.",
           order=32, priority=40, urgent=True,
           when=(event("Event.Threat.Reappeared"),), proof=(event("Event.Threat.Lost"),), fresh=True, hints=(
               hint(2, say="Celui-là se cache quand on le regarde. Ne lui tournez pas le dos dans le noir."),)),

    lesson("Creature.Listen", "Celui qui écoute",
           "Un autre n'a pas d'yeux et chasse au bruit. Accroupi, on passe. Immobile aussi. Un objet lancé ailleurs, {Key}, l'attire.",
           order=33, key="IA_Throw", priority=45, urgent=True, fresh=True,
           when=(event("Event.Threat.Seen", LISTENER), event("Event.Threat.Hunting", LISTENER)), close=(event("Event.Threat.Lost", LISTENER),),
           proof=(pressed("Action.Crouch"),), hints=(
               hint(1.5, say="Celui-là n'a pas d'yeux. Il vous entend. Baissez-vous, et doucement."),
               hint(6, screen="S'accroupir : {Key}", key="IA_Crouch", seconds=6))),

    lesson("Hide", "Se cacher",
           "Casier, dessous de lit : {Key} pour entrer et sortir. Ce qui vous a vu entrer ouvrira. Le reste écoute devant la porte.",
           order=56, key="IA_Interact", priority=35, urgent=True,
           when=(event("Event.Threat.Heard"),), close=(event("Event.Threat.Seen"), event("Event.Threat.Lost")),
           proof=(event("Event.Stealth.Hid"),), hints=(
               hint(2, say="Quelque chose vous a entendu. Un casier, un dessous de lit : disparaissez."),
               hint(8, screen="Se cacher : {Key} devant un casier ou un lit", key="IA_Interact", seconds=6))),

    lesson("Breath", "Retenir son souffle",
           "Caché, on vous entend encore respirer. Retenir son souffle : {Key} maintenue. Neuf secondes au mieux, moins après une course.",
           order=57, key="IA_HoldBreath", priority=36, urgent=True,
           when=(event("Event.Stealth.Hid"),), close=(event("Event.Stealth.Left"),), proof=(event("Event.Stealth.BreathHeld"),), hints=(
               hint(5, screen="Retenir son souffle : maintenir {Key}", key="IA_HoldBreath", seconds=6),)),

    # The crew says it first (Docs/Voix, Apex.*). She is never named.
    lesson("Creature.Watcher", "Quand les lampes brillent trop",
           "Des lampes qui montent toutes seules annoncent quelque chose qui suit la lumière. Éteignez, attendez dans le noir. Une zone sans courant abrite.",
           order=34, priority=60, urgent=True, fresh=True,
           when=(event("Event.Apex.Near"),), close=(event("Event.Apex.Left"),), hold=(LAMP_OFF,), lasts=120,
           stuck=(event("Event.Apex.Touched"),), proof=(event("Event.Flashlight.Off"),), hints=(
               hint(14, say="Surtension autour de vous. Ce qui vient suit la lumière. Éteignez."),
               hint(6, screen="Éteindre la lampe : {Key}", key="IA_ToggleFlashlight", seconds=8)),
           ack="Restez dans le noir. Les lampes vous diront quand c'est fini."),

    lesson("Nest", "Les nids",
           "Un nid grossit, essaime et mange les réserves. Feu, explosif ou lumière tenue dessus en viennent à bout. Une équipe aussi.",
           order=35,
           when=(event("Event.Nest.Discovered"),), proof=(event("Event.Nest.Destroyed"),), hints=(
               hint(25, screen="Un nid craint le feu, les explosifs et la lumière tenue dessus", seconds=8),)),

    lesson("Growth", "Ce qui pousse",
           "Le vaisseau est envahi zone après zone. La lame coupe, mais ça repousse. Le chalumeau, {Key} maintenue, tient plus longtemps.",
           order=36, key="IA_GrowthTorch", priority=8,
           when=(event("Event.Growth.StageChanged"),), hold=(AWAY, CHOICE_TIME), lasts=1800, proof=(event("Event.Growth.Torch.Started"),), hints=(
               hint(40, say="Quelque chose pousse dans les parois. Votre chalumeau l'arrête un temps. Il a vingt secondes de gaz."),
               hint(8, screen="Chalumeau : maintenir {Key}", key="IA_GrowthTorch", seconds=8))),

    # ---- Staying alive ---------------------------------------------------------------------------------------
    lesson("Battery", "Les piles",
           "Changer la pile : {Key}. Une lampe qui faiblit prévient avant de s'éteindre.",
           order=37, key="IA_UseBattery", priority=30, urgent=True,
           when=(event("Event.Flashlight.BatteryLow"),), close=(event("Event.Mission.Succeeded"),), hold=(WATCHED,), lasts=120,
           proof=(event("Event.Flashlight.Recharged"),), hints=(
               hint(9, say="Votre lampe faiblit. Les casiers de service gardent parfois des piles."),
               hint(8, screen="Changer la pile : {Key}", key="IA_UseBattery", seconds=8))),

    lesson("Crank", "La dynamo",
           "Sans piles, la lampe a une dynamo : {Key} maintenue. Elle rend peu de charge, et son cliquet s'entend.",
           order=58, key="IA_CrankFlashlight", priority=29,
           when=(event("Event.Flashlight.BatteryEmpty"),), close=(event("Event.Flashlight.Recharged"),), hold=(WATCHED,), lasts=60,
           proof=(event("Event.Flashlight.Crank"),), hints=(
               hint(5, say="Plus de piles. Votre lampe a une dynamo. Elle est lente, et elle s'entend."),
               hint(6, screen="Dynamo : maintenir {Key}", key="IA_CrankFlashlight", seconds=8))),

    lesson("Heal", "Se soigner",
           "Se soigner : {Key}, avec ce qu'on a sur soi. Une blessure ne se referme pas toute seule.",
           order=38, key="IA_UseHealth", priority=28,
           when=(when(hurt(0.5), 4.0),), close=(when(no(hurt(0.5)), 2.0),), proof=(pressed("Action.Use.Health"), event("Event.Consumable.Used", "Consumable.Health")), hints=(
               hint(5, say="Vous perdez du sang. Je l'entends à vos pas. Soignez-vous avant de repartir."),
               hint(6, screen="Se soigner : {Key}", key="IA_UseHealth", seconds=8)),
           reminder=(1200.0, hint(0, screen="Se soigner : {Key}", key="IA_UseHealth", seconds=6))),

    lesson("Food", "Manger",
           "Manger : {Key}. La faim affaiblit, et un ventre qui gronde s'entend.",
           order=39, key="IA_UseFood",
           when=(event("Event.Need.Growl"),), proof=(pressed("Action.Use.Food"), event("Event.Consumable.Used", "Consumable.Food")), hints=(
               hint(5, say="Votre glycémie baisse. Mangez quelque chose. Je ne peux pas le faire pour vous."),
               hint(20, screen="Manger : {Key}", key="IA_UseFood", seconds=8))),

    lesson("CrewRelay", "Prendre la relève",
           "Qui tombe en mission est remplacé. Le corps garde ses affaires : on le fouille, on le porte. Un lit d'infirmerie peut encore le sauver.",
           order=47, priority=40,
           when=(event("Event.Crew.Relay"),), proof=(event("Event.Crew.MemberRecovered"),), hints=(
               hint(25, say="Le corps est resté là où il est tombé, avec ses affaires. L'infirmerie peut encore le sauver."),
               hint(60, screen="Le corps est sur la carte : fouiller, porter, allonger sur un lit d'infirmerie", seconds=12))),

    # ---- Weapons ---------------------------------------------------------------------------------------------
    lesson("Weapon.Found", "Les armes",
           "Une arme trouvée est déjà usée et presque vide. Deux au plus sur soi. Attaquer : {Key}. Tout ce qui vit autour l'entendra.",
           order=48, key="IA_WeaponAttack", priority=22,
           when=(event("Event.Weapon.Taken"),), proof=(pressed("Action.Weapon.Attack"),), hints=(
               hint(4, screen="Attaquer : {Key}. Chaque coup s'entend", key="IA_WeaponAttack", seconds=7),)),

    lesson("Weapon.Reload", "Recharger",
           "Recharger, ou débloquer une arme enrayée : {Key}.",
           order=49, key="IA_WeaponReload", priority=55, urgent=True,
           when=(event("Event.Weapon.Empty"),), close=(event("Event.Weapon.Dropped"),), proof=(event("Event.Weapon.Reload"),), hints=(
               hint(1, screen="Recharger : {Key}", key="IA_WeaponReload", seconds=6),)),

    lesson("Weapon.Jam", "Une arme enrayée", None, priority=56, urgent=True,
           when=(event("Event.Weapon.Jammed"),), close=(event("Event.Weapon.Dropped"),), stuck=(event("Event.Weapon.Jammed"),),
           proof=(event("Event.Weapon.JamCleared"),), hints=(
               hint(0.5, screen="Arme enrayée : {Key}", key="IA_WeaponReload", seconds=6),)),

    lesson("Weapon.Worn", "Une arme fatiguée",
           "Une arme usée disperse et s'enraye, puis casse. L'établi la rafistole, un peu moins bien à chaque fois.",
           order=50, priority=7,
           when=(event("Event.Weapon.Worn"),), hold=(AWAY,), lasts=1800, proof=(event("Event.Weapon.Repaired"),), hints=(
               hint(30, say="Cette arme vous lâchera un jour. Passez par l'établi avant.", show=(A + "Workbench",)),)),

    # ---- The ship --------------------------------------------------------------------------------------------
    lesson("Shortcut", "Les raccourcis",
           "Une porte barrée, une échelle repliée, un conduit encombré : ouverts une fois, ils le restent. La carte et le terminal disent comment.",
           order=51, priority=9,
           when=(event("Event.Shortcut.Spotted"), event("Event.Shortcut.WrongSide")), proof=(event("Event.Shortcut.Unlocked"),), hints=(
               hint(20, screen="Raccourci repéré : la carte dit comment l'ouvrir", seconds=8),)),

    lesson("Bulkhead", "Les cloisons",
           "Une alerte scelle les cloisons. La manivelle de secours les rouvre, et s'entend de loin.",
           order=52, priority=25,
           when=(event("Event.Passage.Sealed"),), proof=(event("Event.Passage.Cranking"),), hints=(
               hint(4, say="Les cloisons se sont scellées. Il y a une manivelle de secours. Elle s'entend de loin."),)),

    lesson("ZeroG", "Sans gravité",
           "Sans gravité, on flotte. Se pousser contre une paroi : {Key}. Quand elle revient, elle revient d'un coup.",
           order=53, key="IA_Jump", priority=45, urgent=True, fresh=True,
           when=(event("Event.Gravity.Lost"),), close=(event("Event.Gravity.Restored"),), proof=(pressed("Action.Jump"),), hints=(
               hint(2, say="Plus de gravité dans votre section. Poussez-vous contre les parois. Doucement."),
               hint(10, screen="Se propulser : {Key} contre une paroi", key="IA_Jump", seconds=8)),
           ack="Voilà. Quand la gravité revient, elle revient d'un coup. Gardez une main sur quelque chose."),

    lesson("Survivors", "Les survivants",
           "Des passagers barricadés marchandent, contre de l'argent ou des informations. Ils mentent parfois.",
           order=54, priority=35,
           when=(event("Event.Survivor.Met"),), proof=(event("Event.Survivor.DealDone"),), hints=(
               hint(3, say="Quelqu'un derrière cette porte. Écoutez ce qu'il propose. Et ne le croyez pas sur parole."),)),

    lesson("Sabotage", "Ce n'est pas un accident",
           "Certaines pannes sont des sabotages. Les indices disent des choses de leur auteur, à reporter au tableau d'enquête.",
           order=55, priority=35,
           when=(event("Event.Sabotage.Revealed"),), proof=(event("Event.Sabotage.Testimony"), event("Event.Sabotage.Solved")), hints=(
               hint(4, say="Cette panne n'a rien d'accidentel. Le tableau d'enquête est en salle de commandes."),)),
]

# Lessons of older versions of the game: onboarding_setup.py --overwrite deletes their assets.
GONE = ["Interact"]
