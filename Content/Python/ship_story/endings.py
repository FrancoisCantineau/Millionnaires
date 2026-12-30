"""How the game can end, as data: read by endings_content.py (Unreal) and by Tools/CodeChecks/check_endings.py.
Explained in Docs/Fin/README.md. PROPOSED, not validated by François: everything here can change.

RULES (on top of those of table.py)
  - No game over: nothing ends unless the player chooses it, and the game goes on after an epilogue.
  - Nobody explains the creatures nor the light, not even at the end.
  - An epilogue never names a crew member: anyone may be dead. It never says that nobody is missing: someone may be.
    It never says who the saboteur was.

Texts of the stages and of the choices are written with accents and lose them on the old screens (terminals.plain).
"""

# The final decision begins once the player knows this (taught by the question "Le message en attente", table.py).
STARTS_WITH = ["Knowledge.Story.Call"]

# Where the choices are offered: the "ENDING" lines of terminals.py.
CAPTAIN, BEACON = "Captain", "Beacon"
PLACES = [CAPTAIN, BEACON]

SIGNATURE = {"knows": "Knowledge.Story.Signature", "not_at": [BEACON],
             "missing": "Article 12 : il manque la signature d'un membre du comité.\n\nLe siège d'Édouard Lenoir est passé à sa fille.\n\n"
                        "La balise de secours, aux machines, ne demande pas de signature."}
WORDS = "Il manque les mots.\n\nLe capitaine cherchait une phrase qui les ferait venir sans danger. Pour l'écrire, il faut comprendre ce que la lumière " \
        "cherche dans la sous-station B, et d'où vient ce qui pousse."
THE_WORDS = [{"knows": "Knowledge.Story.Dark", "missing": WORDS}, {"knows": "Knowledge.Story.Water", "missing": WORDS}]

HOURS_ON_THE_WAY = 24.0     # ship hours: 30 minutes of play

SEND_AWAY = {"id": "SendAway", "label": "Leur dire que tout va bien",
             "confirm": "« Fausse alerte. État nominal. Bonne route. »\n\nIls repartiront. Ils ne reviendront pas.\n\nLes renvoyer ?",
             "result": "Message transmis. Le remorqueur retire ses amarres.",
             "tags": ["Ending.Choice.SendAway"], "goes_to": "Closed", "ending": "Nominal"}

# id, title, body, tags (Event.Ending.Stage), teaches, hours + then (moves on by itself), choices.
STAGES = [
    {"id": "Decision", "title": "L'appel de détresse", "tags": ["Ending.Stage.Decision"], "teaches": ["Knowledge.Ending.SignatureWanted"],
     "body": "Le message du capitaine est prêt depuis la nuit du gala.\n\nIl peut partir tel qu'il l'a écrit. Il peut partir avec une phrase de plus, "
             "si quelqu'un la trouve. Depuis sa messagerie, il peut aussi être effacé.\n\n"
             "Le navire qui l'entendra viendra s'amarrer, et demandera qu'on lui ouvre.",
     "choices": [
         {"id": "SendPlain", "label": "Envoyer l'appel tel quel", "needs": [SIGNATURE],
          "confirm": "« Cinq cents personnes à bord. Demandons assistance immédiate. »\n\nQuelqu'un viendra.\n\nEnvoyer ?",
          "result": "Message transmis.", "tags": ["Ending.Choice.Plain"], "goes_to": "ComingPlain"},
         {"id": "SendDark", "label": "Envoyer, avec une phrase de plus", "needs": [SIGNATURE] + THE_WORDS,
          "confirm": "« Venez tous feux éteints. Ne buvez rien. N'ouvrez qu'à ceux qui disent leur nom. »\n\nEnvoyer ?",
          "result": "Message transmis, avec l'ajout.", "tags": ["Ending.Choice.Dark"], "goes_to": "ComingDark"},
         {"id": "Erase", "label": "Effacer l'appel", "places": [CAPTAIN],
          "confirm": "Personne ne saura. Personne ne viendra.\n\nCe choix ne se reprend pas. Effacer ?",
          "result": "Message supprimé.", "tags": ["Ending.Choice.Erase"], "goes_to": "Closed", "ending": "Nominal"},
     ]},
    {"id": "ComingPlain", "title": "L'Orphée est en route", "teaches": ["Knowledge.Ending.CallSettled"],
     "body": "Remorqueur Orphée, quatre personnes. Une journée de route.\n\nIls ont allumé tous leurs projecteurs, pour qu'on les voie arriver.",
     "hours": HOURS_ON_THE_WAY, "then": "DockedPlain"},
    {"id": "ComingDark", "title": "L'Orphée est en route", "teaches": ["Knowledge.Ending.CallSettled"],
     "body": "Remorqueur Orphée, quatre personnes. Une journée de route.\n\nIls naviguent tous feux éteints. On ne les verra pas arriver.",
     "hours": HOURS_ON_THE_WAY, "then": "DockedDark"},
    {"id": "DockedPlain", "title": "L'Orphée est à quai", "tags": ["Ending.Stage.Docked"],
     "body": "Le sas est fermé de l'intérieur. Quatre personnes attendent de l'autre côté, dans la lumière de leurs projecteurs.\n\n"
             "Rien ne presse. Ils ont dit qu'ils attendraient.",
     "choices": [
         {"id": "OpenPlain", "label": "Ouvrir le sas", "confirm": "Tout le monde partira. Tout ce qui respire.\n\nOuvrir ?",
          "result": "Ouverture en cours.", "tags": ["Ending.Choice.Open"], "ending": "Door"},
         SEND_AWAY,
     ]},
    {"id": "DockedDark", "title": "L'Orphée est à quai", "tags": ["Ending.Stage.Docked"],
     "body": "Le sas est fermé de l'intérieur. Quatre personnes attendent de l'autre côté, dans le noir, sans un mot.\n\nRien ne presse. Ils ont dit qu'ils "
             "attendraient.",
     "choices": [
         {"id": "OpenDark", "label": "Éteindre le vaisseau, et ouvrir", "confirm": "Un pont après l'autre, jusqu'au dernier. Puis le sas.\n\nOuvrir ?",
          "result": "Extinction en cours.", "tags": ["Ending.Choice.Open"], "ending": "Dark"},
         dict(SEND_AWAY, id="SendAwayDark"),
     ]},
    {"id": "Closed", "title": "Aucun message en attente", "teaches": ["Knowledge.Ending.CallSettled"],
     "body": "Aucun message en attente. Aucun navire à proximité.\n\nÉtat général : nominal."},
]

# fact, bus event, once per name. Choices are facts too, under their id.
COUNTERS = [
    ("Met", "Event.Survivor.Met", True),
    ("Fallen", "Event.Dispatch.Agent.Dead", True),
    ("Solved", "Event.Sabotage.Solved", False),
]


def yes(fact):
    return (fact, 1, -1)


def no(fact):
    return (fact, 0, 0)


# id, title, going_on (under the title: what "Rester à bord" means), pages: (text, conditions...).
EPILOGUES = [
    {"id": "Door", "title": "La porte ouverte",
     "going_on": "Le sas est encore fermé. Rien de tout cela n'a eu lieu.",
     "pages": [
         ("Le sas met quarante secondes à s'ouvrir.\n\nDe l'autre côté, il y a quatre personnes en combinaison orange, une civière pliée, et une lumière très blanche.",),
         ("Ils demandent où sont les blessés.\n\nC'est la première chose qu'ils demandent. On se regarde. Personne ne sait par qui commencer.",),
         ("Des portes s'ouvrent dans les suites. Ceux qui négociaient à travers le bois sortent un par un, en clignant des yeux. "
          "Ils ont mis leur manteau.", yes("Met")),
         ("Dans les suites, aucune porte ne s'ouvre. On n'était jamais allé y frapper.\n\nQuelqu'un crie dans le couloir que le bateau s'en va. "
          "On attend un peu. On s'en va.", no("Met")),
         ("L'équipage fait passer ses morts avant les bagages. Aucun passager ne proteste.", yes("Fallen")),
         ("L'équipage embarque le dernier. On se compte à la main, deux fois, comme au départ. Il n'y a personne à porter.", no("Fallen")),
         ("On donne un nom aux secours, celui qui coupait le courant. Ils le notent sur un formulaire.\n\nIl n'y avait pas de case prévue pour ça.", yes("Solved")),
         ("On n'a jamais su qui coupait le courant.\n\nSi c'est quelqu'un qui est monté avec les autres, il a dit merci, comme tout le monde.", no("Solved")),
         ("À bord de l'Orphée, un matelot compte les passagers pour répartir l'air. Il mesure ce que tout le monde respire.\n\nIl recommence deux fois. "
          "Il trouve plus de monde qu'il n'en est monté.",),
         ("Trois semaines plus tard, un port d'Europe signale une consommation anormale. Onze pour cent de trop.\n\n"
          "Tous les quais sont illuminés. C'est pour les accueillir.",),
     ]},
    {"id": "Dark", "title": "Tous feux éteints",
     "going_on": "Le sas est encore fermé. Rien de tout cela n'a eu lieu.",
     "pages": [
         ("On éteint l'Eurydice un pont après l'autre, comme Brandt le faisait la nuit.\n\nSur le dernier, la lumière hésite devant le sas. "
          "Elle n'y trouve rien à boire. Elle remonte vers les salons vides.",),
         ("On passe un par un, dans le noir, en disant son nom à voix haute. De l'autre côté, quelqu'un le répète et le note.\n\n"
          "MERIDIAN demande qu'on ajoute la colonne à son registre.",),
         ("Ceux des suites ont soufflé leurs bougies eux-mêmes. On connaissait leurs voix, à force de parler à travers les portes. "
          "C'est ce qui les a fait entrer.", yes("Met")),
         ("On appelle dans le couloir des suites. Des gens répondent.\n\nOn n'a jamais entendu leurs voix avant ce soir. "
          "On ne peut pas savoir. On referme.", no("Met")),
         ("On lit aussi le nom des morts de l'équipage, pour que le compte soit juste.", yes("Fallen")),
         ("L'équipage passe le dernier. Il n'a pas de mort à nommer. On le vérifie à voix basse, deux fois.", no("Fallen")),
         ("On rend aussi le nom de celui qui coupait le courant. Pour une fois, le noir vient de nous.", yes("Solved")),
         ("Quelqu'un, pendant des jours, a coupé le courant de ce vaisseau. On n'a pas trouvé qui.\n\nCe soir, tout le monde l'a fait.", no("Solved")),
         ("À la fin, il reste des voix derrière la porte. Elles disent des noms, elles aussi. Très juste.\n\nCe sont des noms déjà donnés.",),
         ("L'Orphée ne rallume qu'au bout d'une heure. Personne n'a emporté d'eau.\n\nPuis quarante jours de quarantaine, dans un dock sans fenêtre. "
          "Personne ne se plaint des lampes.",),
         ("Dernier rapport de l'Eurydice, vingt heures précises.\n\nEffectif attendu : 500. Manquants : voir la liste des noms.\n\n"
          "La compagnie a une question.",),
     ]},
    {"id": "Nominal", "title": "État nominal",
     "going_on": "La nuit continue. Quelqu'un doit bien tenir la salle de commandes.",
     "pages": [
         ("Le message met une seconde à disparaître. Il avait attendu tout ce temps une signature.", yes("Erase")),
         ("L'Orphée reste encore onze minutes à quai. Puis son pilote souhaite une bonne traversée à tout le monde, et les amarres se détachent.", no("Erase")),
         ("À vingt heures, MERIDIAN envoie son rapport à la compagnie. État général : nominal.\n\n"
          "C'est la première fois que quelqu'un, à bord, l'a dit avant elle.",),
         ("Dans les suites, on continue d'aller frapper aux portes. On dit son nom avant, pour qu'ils sachent que c'est quelqu'un.", yes("Met")),
         ("Dans les suites, on frappe de l'intérieur, certaines nuits. On n'y est jamais allé. On n'y va pas.", no("Met")),
         ("À table, l'équipage garde les places des absents. On met les couverts. C'est plus simple que d'expliquer.", yes("Fallen")),
         ("L'équipage dîne ensemble, tous les soirs. On parle de tout, sauf du sas.", no("Fallen")),
         ("On sait qui coupait le courant. À la longue, on lui dit bonjour.", yes("Solved")),
         ("Les coupures continuent. On ne cherche plus qui.", no("Solved")),
         ("À J+365, la fortune de trois cent douze résidents cesse d'appartenir à un pays. MERIDIAN diffuse une annonce, avec ses félicitations.\n\n"
          "Elle souhaite une bonne soirée aux six cent quarante personnes à bord.",),
         ("Personne ne viendra. Sur Europe, les ports sont pleins de lumière, et tout le monde y dort bien.",),
     ]},
]
