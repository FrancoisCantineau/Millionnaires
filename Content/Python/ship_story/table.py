"""The story of the ship, in fragments. Pure data: read by story_content.py and terminals_content.py (Unreal) and by
Tools/CodeChecks/check_story.py. What really happened, and what is still François's to decide: Docs/Histoire/README.md.

RULES OF THE STORY (a new fragment must respect them)
  - The saboteur is drawn at random in each game: no fragment says who did, or did not, cut the current SINCE the gala.
    A motive, a habit, a lie: yes. A proof: never.
  - Nobody explains the creatures nor the light. A fragment says what its author saw, not what it is. Nobody names the light.
  - Dates are "J+n", days since the departure. The gala is J+214. The game starts at J+218.
  - 500 people left: 312 passengers, 188 crew.
  - No villain: each one took a small decision they could defend.
"""

SHIP = "Eurydice"
CAPTAIN = "Anselme Corvin"
GALA_DAY = 214
TODAY = 218

# id (tag Story.Thread.<id>), question, still missing (shown once started), needed (fragments before it can be put together), must
# (fragments it cannot do without), conclusion, teaches.
THREADS = [
    {"id": "Substation", "title": "Les nuits de la sous-station B",
     "question": "Pourquoi le chef mécanicien coupait-il le courant la nuit ?",
     "needed": 4, "must": ["b_readings", "b_notebook", "mail_night"],
     "conclusion": "Le réacteur n'avait rien. Brandt coupait le courant pour affamer ce qui venait le boire dans la sous-station B, et il l'avait caché "
                   "derrière une histoire de délestage. Sans courant, cette lumière s'en va. Mais elle ne disparaît pas : elle va ailleurs, là où c'est allumé.\n\n"
                   "Une nuit avant le gala, quelqu'un a coupé la sous-station avec le compte de Brandt. Lui écrit qu'il dormait.",
     "teaches": ["Knowledge.Story.Dark"]},
    {"id": "Water", "title": "Ce qui pousse",
     "question": "D'où vient ce qui pousse dans les gaines ?",
     "needed": 4, "must": ["w_barge", "w_filters"],
     "conclusion": "La compagnie a supprimé le ravitaillement. Le vaisseau a bu la glace des anneaux de Saturne. Quand les filtres ont manqué, on les a "
                   "contournés, avec une signature en bas de la page. L'eau est allée aux serres d'abord, puis partout où passent les gaines.\n\n"
                   "Était-ce vivant dans la glace, ou est-ce né ici, de la chaleur et du courant ? Rien de ce qui est à bord ne permet de le dire.",
     "teaches": ["Knowledge.Story.Water"]},
    {"id": "Vote", "title": "Le vote",
     "question": "Le danger était connu. Pourquoi ne pas être rentrés ?",
     "needed": 5, "must": ["v_brochure", "v_minutes", "v_lenoir", "m_lenoir"],
     "conclusion": "Un résident qui passe trois cent soixante-cinq jours hors de toute juridiction ne doit plus d'impôt à personne. Une escale, un secours, "
                   "et le compte repart de zéro. À J+171, après une disparition, sept d'entre eux ont voté. Quatre voix pour continuer, trois pour rentrer.\n\n"
                   "Le capitaine s'est incliné. Édouard Lenoir préparait un second vote. Il est mort avant."},
    {"id": "Count", "title": "Le compte",
     "question": "Combien sommes-nous à bord ?",
     "needed": 4, "must": ["c_manifest", "c_air", "c_daily"],
     "conclusion": "Cinq cents personnes sont parties. Depuis, il en est mort beaucoup. Et le vaisseau en compte davantage chaque jour.\n\n"
                   "MERIDIAN ne ment pas. Elle ne compte pas des visages, elle compte ce qui respire. Pour elle, personne ne manque. "
                   "Tous les soirs, elle l'écrit à la compagnie.",
     "teaches": ["Knowledge.Story.Queue"]},
    {"id": "Gala", "title": "La nuit du gala",
     "question": "Que s'est-il passé à J+214, à 21 h 52 ?",
     "needed": 4, "must": ["g_speech", "g_minutes", "g_orchestra"],
     "conclusion": "Le capitaine allait annoncer le retour. Pour lui faire honneur, on a rallumé tous les ponts d'un coup, après des nuits de noir. "
                   "L'autre lumière est venue à celle-là.\n\n"
                   "Quand les lampes ont lâché, MERIDIAN a cru à une fuite et a fermé les cloisons en quarante secondes, comme on le lui avait appris. "
                   "Chacun est resté enfermé avec ce qui se trouvait de son côté."},
    {"id": "Reasons", "title": "Chacun ses raisons",
     "question": "Qui, à bord, avait intérêt à ce que le courant tombe ?",
     "needed": 6, "must": ["b_notebook", "m_notebook", "s_vandermeer", "s_isadora", "s_roux", "s_meridian"],
     "conclusion": "Une assurance, un deuil, des dossiers à faire oublier, une dette, un secret, un ordre reçu. Tous les six avaient une raison.\n\n"
                   "Une raison n'est pas une preuve. Les preuves sont restées sur place, là où le courant a été coupé, et le tableau d'enquête est fait pour elles."},
    {"id": "Call", "title": "Le message en attente",
     "question": "Quelqu'un sait-il que nous sommes ici ?",
     "needed": 5, "must": ["k_charter", "k_log", "k_queue", "k_last"],
     "conclusion": "Personne ne vient, parce que personne ne sait. L'appel de détresse est écrit depuis la nuit du gala, 22 h 03. "
                   "Il attend une signature du comité des résidents.\n\n"
                   "Cette signature est à bord : Isadora Lenoir a hérité du siège de son père. Le capitaine le savait. Il savait aussi que celui qui viendra "
                   "devra s'amarrer, et ouvrir la porte. Il est descendu à la balise avec cette idée, et il n'est pas remonté.",
     "teaches": ["Knowledge.Story.Call"]},      # opens the final decision (endings.py)
]

# Where the words are:
#   Paper, Object, Recorder   placed by hand in the level (Story Document, Fragment Id = the id here), in zone "zone"
#   Terminal                  a file of the terminal "on" (terminals.py), its id is the fragment's
#   Seen                      noticed by the player when "when" happens: (event, tags it must carry)
#   Announcement              said by the ship when "when" happens
#   Told                      learned with the knowledge "when" gives
# lead: what the folder says of it once a found fragment points to it ("points"). About 900 characters at most for a page held in the hand.
FRAGMENTS = [
    # ---- The nights of substation B -----------------------------------------------------------------------------------
    {"id": "mail_cuts", "threads": ["Substation"], "kind": "Terminal", "on": "Engineering", "zone": "Zone.Quarter.Tech", "day": 212, "time": "08:40",
     "title": "Coupures tournantes", "lead": "Brandt annonçait ses coupures par message. Le terminal d'ingénierie les a gardés.", "author": "H. Brandt, chef mécanicien",
     "body": "À tous,\n\nLe réacteur ne tient plus la charge. Je coupe le pont 2 la nuit. Si vous avez besoin de lumière, prenez-la aux boutiques, "
             "plus personne n'y va.\n\nH.B.",
     "points": ["b_notebook"]},
    {"id": "mail_night", "threads": ["Substation"], "kind": "Terminal", "on": "Engineering", "zone": "Zone.Quarter.Tech", "day": 214, "time": "06:00",
     "title": "Re: journal de nuit", "lead": "Le terminal d'ingénierie note qui ouvre une session, et à quelle heure.", "author": "MERIDIAN",
     "body": "Rapport automatique.\n\nOuverture de session BRANDT à 03:12 depuis ENG-04.\nDélestage manuel de la sous-station B à 03:19.\n\n"
             "Aucune anomalie signalée.",
     "teaches": ["Knowledge.Clue.Terminal.NightShift"], "points": ["b_notebook"]},
    {"id": "mail_massa", "threads": ["Reasons"], "kind": "Terminal", "on": "Engineering", "zone": "Zone.Quarter.Tech", "day": 213, "time": "17:02",
     "title": "Inventaire infirmerie", "author": "Dr Massa",
     "body": "Hugo,\n\nIl manque encore de l'insuline. Je garde la pharmacie fermée. Si tu passes, le code est dans mon carnet, pas sur le réseau.\n\nA.M.",
     "points": ["m_notebook"]},
    {"id": "brandt_memo", "threads": [], "kind": "Terminal", "on": "Engineering", "zone": "Zone.Quarter.Tech", "day": 190,
     "title": "aide-mémoire.txt", "author": "H. Brandt",
     "body": "Compte réseau : brandt\nMot de passe : ORPHEE-42\n\nNe pas oublier de le changer. (je ne le changerai pas)",
     "teaches": ["Knowledge.Code.BrandtAccount"]},
    {"id": "brandt_letter", "threads": ["Substation"], "kind": "Terminal", "on": "Engineering", "zone": "Zone.Quarter.Tech", "day": 205,
     "title": "lettre_non_envoyée.txt", "author": "H. Brandt",
     "body": "Marthe,\n\nLe Calypso doit toujours dormir au port. Quand on rentrera je le repeindrai. Je n'ai dit à personne ce qui se passe la nuit "
             "dans la sous-station B. Je ne sais pas à qui faire confiance.",
     "points": ["b_readings"]},
    {"id": "b_readings", "threads": ["Substation"], "kind": "Terminal", "on": "Engineering", "zone": "Zone.Quarter.Tech", "day": 204,
     "title": "relevés_B.txt", "author": "H. Brandt",
     "lead": "Brandt gardait des relevés dans son dossier personnel, sur le terminal d'ingénierie.",
     "body": "J+196, 02:40. La B donne 11 % de trop. Aucun appareil ne tire autant. Lumière sous la porte. Disjoncteurs ouverts.\n\n"
             "J+197. Pareil. J'ai attendu dans le couloir. Les lampes montent, puis redescendent, comme quelqu'un qui respire.\n\n"
             "J+199. J'ai coupé la B entière. Trente secondes de noir. La lumière est sortie, elle est passée devant moi. Je n'ai pas bougé. "
             "Je crois qu'elle ne m'a pas vu, ma lampe était éteinte.\n\n"
             "J+201. Coupé à 2 h. Rien dans la B. Mais le pont 2 tire 11 % de trop.\n\n"
             "J+204. Ce n'est pas une panne, ça mange. Tant que c'est noir ça s'en va. Je vais raconter que le réacteur fatigue.",
     "points": ["b_notebook", "m_lenoir"]},
    {"id": "b_notebook", "threads": ["Substation", "Reasons"], "kind": "Paper", "zone": "Zone.Technical.Substation", "day": 214, "time": "07:30",
     "title": "Carnet de quart", "author": "H. Brandt",
     "lead": "Brandt tenait un carnet de quart. Il n'a pas dû le laisser loin de la sous-station B.",
     "body": "J+211. J'ai tout dit au capitaine. Il n'a pas ri. Il m'a demandé combien de nuits je tiendrais comme ça.\n\n"
             "J+213. Ils veulent illuminer les trois ponts pour le gala. J'ai dit non. On m'a dit que ce n'était pas une question.\n\n"
             "J+214. MERIDIAN me félicite pour le délestage de cette nuit. Je n'ai rien délesté cette nuit. J'ai dormi, pour la première fois depuis des "
             "semaines, avec un cachet de Massa.\n\n"
             "Si quelqu'un a coupé la B, c'est ailleurs maintenant. Et ce soir tout sera allumé.",
     "points": ["g_minutes", "g_speech"]},
    {"id": "b_relay", "threads": ["Substation"], "kind": "Seen", "zone": "Zone.Technical.Substation", "when": ("Event.Repair.Done", ["Objective.SubstationB.Relay"]),
     "title": "Le capot du relais", "author": "",
     "body": "La peinture du capot a cloqué, à hauteur d'épaule. Deux taches claires, larges comme des paumes, sans une trace de suie.\n\n"
             "Ce n'est pas une brûlure de court-circuit. On dirait que quelqu'un s'est longtemps appuyé là pour se réchauffer.",
     "points": ["mail_night"]},

    # ---- What grows ---------------------------------------------------------------------------------------------------
    {"id": "w_barge", "threads": ["Water"], "kind": "Paper", "zone": "Zone.Cargo", "day": 64,
     "title": "Avis d'annulation", "author": "Orion Cruise Lines, service des opérations",
     "lead": "Le ravitaillement a été annulé. Le bordereau est peut-être resté à la soute.",
     "body": "Objet : barge de ravitaillement n° 2\n\nLa rotation prévue à J+90 est supprimée. Le vaisseau dispose de tout l'équipement nécessaire pour "
             "produire son eau à partir de la glace des anneaux.\n\nCette mesure ne doit pas être présentée aux résidents comme une économie. Formule "
             "recommandée : « une eau de quatre milliards d'années, servie à votre table ».\n\n"
             "(Au crayon, une autre écriture :) Et les cartouches de filtre, elles étaient sur la barge ?",
     "points": ["w_ice", "w_filters"]},
    {"id": "w_ice", "threads": ["Water"], "kind": "Paper", "zone": "Zone.Cargo", "day": 71,
     "title": "Carnet de vol de la Pétrel", "author": "N. Ferrand, pilote",
     "lead": "Une navette est allée chercher la glace. Une pilote note tout. La Pétrel est amarrée près de la soute.",
     "body": "Vol 31. Bloc de quatre tonnes, bord de l'anneau B. Arrimé sans histoire.\n\n"
             "Vol 34. On me demande des blocs « bien transparents » pour les seaux à champagne. Je pilote une camionnette de glaçons.\n\n"
             "Vol 38. Un bloc sombre à l'intérieur, comme une veine. J'ai proposé de le laisser. La soute a répondu que l'eau, ça se filtre.\n\n"
             "Vol 39. Phares éteints à l'approche pour la photo d'un passager. Le bloc du vol 38 luisait un peu dans la soute. Le reflet de Saturne, sûrement.",
     "points": ["w_oswin1", "w_filters"]},
    {"id": "w_oswin1", "threads": ["Water"], "kind": "Terminal", "on": "Hydroponics", "zone": "Zone.Food.Hydroponics", "day": 96,
     "title": "Journal de culture, bac 7", "author": "Oswin Pell, jardinier",
     "lead": "L'eau va d'abord aux serres. Le jardinier avait un terminal.",
     "body": "J+88. Les tomates ont pris vingt centimètres en une semaine. Le chef est ravi.\n\n"
             "J+92. Il y a dans le bac 7 une racine que je n'ai pas plantée. Fine, blanche, très propre. Elle suit le tuyau chaud.\n\n"
             "J+96. J'en ai coupé un bout. Le lendemain il avait repoussé, tourné vers la lampe de travail. Je laisse. "
             "On ne jette pas quelque chose qui a envie de vivre à ce point.",
     "points": ["w_oswin2"]},
    {"id": "w_oswin2", "threads": ["Water"], "kind": "Terminal", "on": "Hydroponics", "zone": "Zone.Food.Hydroponics", "day": 160,
     "title": "Journal de culture, bacs 1 à 12", "author": "Oswin Pell, jardinier",
     "lead": "Le jardinier a continué son journal de culture après J+96.",
     "body": "J+139. L'eau a un goût, depuis qu'ils ont touché aux filtres. Les racines, elles, adorent.\n\n"
             "J+148. Il n'y a plus un bac qui n'en ait pas. J'ai prévenu. On m'a répondu que les salades n'avaient jamais été aussi belles.\n\n"
             "J+160. Elles sont passées dans la gaine de ventilation. Pas par une fente. Par la grille, en dévissant presque. "
             "Je me suis surpris à leur dire bonsoir.",
     "points": ["w_oswin3", "w_filter"]},
    {"id": "w_filters", "threads": ["Water"], "kind": "Paper", "zone": "Zone.Technical.Workshop", "day": 133,
     "title": "Bon de travail n° 1187", "author": "Atelier de maintenance",
     "lead": "Quelqu'un a touché aux filtres à eau. L'atelier garde ses bons de travail.",
     "body": "Demande : 40 cartouches de filtration, eau brute.\nRéponse de la compagnie : refusé. Prochaine livraison après J+365.\n\n"
             "Solution provisoire : dérivation du filtre principal. L'eau passe directement au circuit des serres et à celui des gaines.\n"
             "Durée prévue : deux semaines.\n\nRisques signalés par l'atelier : « On ne sait pas ce qu'il y a dedans. »\n\n"
             "Bon pour exécution : A. Corvin, capitaine.",
     "points": ["w_oswin2", "k_log", "w_barge"]},
    {"id": "w_filter", "threads": ["Water", "Count"], "kind": "Seen", "zone": "Zone.Technical.Ducts", "when": ("Event.Repair.Done", ["Objective.Smoke.FilterA"]),
     "title": "Dans l'ancien filtre", "author": "",
     "body": "Sous la suie, le filtre est tissé de fils blancs, fins comme des cheveux. Et, pris dedans, de vrais cheveux.\n\n"
             "Longs, gris, attachés par un ruban de satin. Les fils blancs en ont fait le tour, avec soin, comme on emballe un cadeau.",
     "points": ["c_shoes"]},
    {"id": "w_oswin3", "threads": ["Water"], "kind": "Paper", "zone": "Zone.Food.Hydroponics", "day": 207,
     "title": "Étiquette de semis", "author": "Oswin Pell, jardinier",
     "lead": "Le jardinier parlait à ses plantes. Il a peut-être laissé un mot parmi elles.",
     "body": "Bac 7. Semé par personne.\n\nN'aime pas : le froid, le feu, le noir complet.\nAime : l'eau tiède, les tuyaux, qu'on lui parle.\n\n"
             "Si vous lisez ceci et que je ne suis pas là, ne vous fatiguez pas à chercher. Je suis passé derrière le bac. Il y a de la place. Il y fait bon.",
     "points": ["w_filter"]},

    # ---- The vote -----------------------------------------------------------------------------------------------------
    {"id": "v_brochure", "threads": ["Vote"], "kind": "Paper", "zone": "Zone.Passenger.Atrium", "day": 0,
     "title": "Brochure de bienvenue", "author": "Orion Cruise Lines",
     "body": "BIENVENUE À BORD DE L'EURYDICE\nDépart d'Europe : le 3 juin\n\nVous n'êtes pas en croisière. Vous êtes chez vous, et chez vous n'est nulle part.\n\n"
             "Après trois cent soixante-cinq jours consécutifs hors de toute juridiction, votre patrimoine sera réputé apatride. C'est légal, c'est définitif, "
             "et la vue est magnifique.\n\n"
             "(En petits caractères :) Toute escale, tout amarrage et toute assistance d'un navire tiers interrompt le décompte, pour l'ensemble des résidents.",
     "teaches": ["Knowledge.Code.CaptainLog"], "points": ["v_minutes"]},
    {"id": "v_minutes", "threads": ["Vote"], "kind": "Terminal", "on": "Concierge", "zone": "Zone.Passenger.Atrium", "day": 171, "time": "18:30",
     "title": "Comité des résidents, séance du J+171", "author": "Secrétariat du comité",
     "lead": "Les résidents avaient un comité. La conciergerie en gardait les comptes rendus.",
     "body": "Présidence : M. Vandermeer. Sept membres présents.\n\nLe capitaine rapporte la disparition d'un agent d'entretien et une « prolifération végétale » dans "
             "les gaines. Il recommande le retour.\n\nM. Lenoir demande ce que vaut une vie. M. Vandermeer répond que la question est mal posée, et qu'il "
             "reste cent quatre-vingt-quatorze jours.\n\nVote à bulletin secret.\nPour le retour : 3. Pour la poursuite : 4.\n\n"
             "Le comité remercie le capitaine et lui rappelle l'article 12.\nLe cocktail est servi à 19 h.",
     "points": ["v_delacroix", "v_lenoir", "k_charter", "c_tomas"]},
    {"id": "v_delacroix", "threads": ["Vote"], "kind": "Paper", "zone": "Zone.Passenger.Suites", "day": 172,
     "title": "Lettre sur papier à fleurs", "author": "Mme Delacroix",
     "lead": "Quatre voix pour continuer. L'une d'elles a pu avoir des regrets, du côté des suites.",
     "body": "Ma petite Agathe,\n\nHier j'ai levé la main. Enfin, j'ai plié un papier, c'est plus propre. J'ai voté pour rester.\n\n"
             "J'ai pensé à toi, à la maison, à tout ce qu'on te prendrait. Et puis j'ai croisé la jeune femme qui fait ma chambre. Le garçon qui a disparu "
             "était son frère. Elle m'a demandé si je voulais mes oreillers fermes ou moelleux.\n\n"
             "J'ai dit moelleux.\n\nJe ne descendrai pas dîner ce soir.",
     "points": ["c_tomas"]},
    {"id": "v_lenoir", "threads": ["Vote", "Reasons"], "kind": "Paper", "zone": "Zone.Passenger.Suites", "day": 181,
     "title": "Motion pour un second vote", "author": "Édouard Lenoir",
     "lead": "Édouard Lenoir voulait rentrer. Il avait sa suite, et il n'a pas dû en rester là.",
     "body": "Brouillon.\n\nJe possède un tiers de ce vaisseau. Je demande un second vote, à visage découvert cette fois. Que chacun dise à voix haute pour "
             "combien il reste.\n\nMme Delacroix changera d'avis. Cela fait quatre.\n\n"
             "Vandermeer m'a proposé de racheter ma part. Le double de sa valeur. Pour un homme qui prétend que tout va bien, c'est cher.\n\n"
             "Isadora pense que je m'agite trop pour mon cœur. Mon cœur va très bien. Ce sont les lampes de ma chambre qui me fatiguent : elles sont trop fortes, la nuit.",
     "points": ["m_lenoir", "s_vandermeer", "s_isadora"]},
    {"id": "k_company", "threads": ["Vote", "Call"], "kind": "Terminal", "on": "Captain", "zone": "Zone.Command", "day": 213, "time": "11:15",
     "title": "Re: demande de retour anticipé", "author": "Orion Cruise Lines, direction",
     "lead": "Le capitaine a écrit à la compagnie avant le gala. La réponse est dans sa messagerie.",
     "body": "Capitaine,\n\nNous avons bien reçu vos trois messages.\n\nVos rapports quotidiens indiquent un effectif complet et un état nominal. Nous ne voyons "
             "pas ce qui justifierait la rupture de trois cent douze contrats.\n\n"
             "Si vous rentrez, vous rentrerez sans nous.\n\nBon gala.",
     "points": ["c_daily", "g_speech"]},

    # ---- The count ----------------------------------------------------------------------------------------------------
    {"id": "c_manifest", "threads": ["Count"], "kind": "Terminal", "on": "Security", "zone": "Zone.Security", "day": 0, "time": "12:00",
     "title": "Manifeste d'embarquement", "author": "Poste de sécurité",
     "lead": "Le poste de sécurité a compté tout le monde au départ.",
     "body": "Résidents : 312.\nÉquipage : 188.\nTotal : 500.\n\nTout le monde est monté par la même porte. Je les ai comptés moi-même, au compteur à main. "
             "Il n'y a pas eu d'autre porte.\n\nI. Varga",
     "points": ["c_air"]},
    {"id": "c_tomas", "threads": ["Count", "Vote"], "kind": "Paper", "zone": "Zone.Quarter.Hub", "day": 168,
     "title": "Avis de recherche", "author": "L'équipage de nuit",
     "lead": "Un agent d'entretien a disparu avant le vote. Ses collègues l'ont cherché.",
     "body": "TOMAS REIL, entretien, équipe de nuit.\nVu pour la dernière fois à J+166, vers 2 h, près des gaines du pont technique. Il allait changer une ampoule "
             "« qui éclairait trop ».\n\nSa sœur Ana le cherche. Si vous savez quelque chose, cabine 117.\n\n"
             "(Tamponné par-dessus :) DOSSIER CLASSÉ. DÉPART VOLONTAIRE.\n\n(À la main :) Un départ vers où ?",
     "points": ["c_air", "c_shoes"]},
    {"id": "c_air", "threads": ["Count"], "kind": "Terminal", "on": "Security", "zone": "Zone.Security", "day": 199, "time": "23:59",
     "title": "Effectif calculé", "author": "MERIDIAN",
     "lead": "MERIDIAN tient le compte des personnes à bord. Le poste de sécurité en reçoit une copie.",
     "body": "Méthode : air consommé, divisé par l'air qu'il faut à une personne.\n\nJ+0 : 500.\nJ+120 : 500.\nJ+150 : 501.\nJ+168 : 501. (Un départ signalé. "
             "Aucun effet sur le compte.)\nJ+182 : 502. (Un décès signalé. Aucun effet sur le compte.)\nJ+199 : 503.\n\n"
             "Question de la sécurité : « Combien de ces gens ont un nom ? »\nRéponse : « Ma conception ne prévoit pas les noms. »",
     "points": ["c_daily", "c_manifest"]},
    {"id": "c_shoes", "threads": ["Count"], "kind": "Paper", "zone": "Zone.Quarter.Deck2", "day": 209,
     "title": "Calepin de ronde", "author": "B. Keller, steward en chef",
     "lead": "Bram faisait la ronde des cabines. Il notait tout dans un calepin, du côté des quartiers.",
     "body": "J+201. Suite 9 : une chaussure devant la porte. L'autre n'est pas dans la chambre.\n\nJ+204. Suite 14 : pareil.\n\n"
             "J+206. J'ai frappé suite 14. On m'a répondu « entrez ». C'était la voix de Madame. Madame dînait au Zénith, je venais de la servir.\n\n"
             "J+209. Je continue de frapper. Je n'entre plus. Je souhaite une bonne nuit à travers la porte. On me la souhaite aussi.",
     "points": ["g_bram"]},
    {"id": "c_registers", "threads": ["Count"], "kind": "Seen", "zone": "Zone.Quarter.Tech", "when": ("Event.Repair.Done", ["Objective.Ventilation.DamperC"]),
     "title": "Le registre arrière", "author": "",
     "body": "Le volant a été serré depuis l'intérieur de la gaine, là où un adulte ne tient pas.\n\n"
             "Autour, la poussière est tassée par endroits, en rond, comme dans un panier de chien. Il y en a six. Quelqu'un a fermé le registre pour garder la chaleur.",
     "points": ["c_air"]},
    {"id": "c_daily", "threads": ["Count", "Call"], "kind": "Terminal", "on": "Captain", "zone": "Zone.Command", "day": 217, "time": "20:00",
     "title": "Rapport quotidien à la compagnie", "author": "MERIDIAN",
     "lead": "MERIDIAN envoie un rapport chaque soir à la compagnie. Le capitaine en avait la copie.",
     "body": "Envoyé automatiquement.\n\nEffectif attendu : 500.\nEffectif calculé : 511.\nManquants : 0.\n\nOrbite : conforme.\nJours restants : 148.\n\n"
             "État général : NOMINAL.\n\nLa compagnie n'a pas de question.",
     "points": ["k_queue"]},

    # ---- The night of the gala ------------------------------------------------------------------------------------------
    {"id": "g_menu", "threads": ["Gala"], "kind": "Paper", "zone": "Zone.Passenger.Restaurant", "day": 214, "time": "20:00",
     "title": "Carton du gala", "lead": "Il y avait un programme pour la soirée du gala. Le Zénith attendait tout le monde à 22 h.", "author": "Restaurant Le Zénith",
     "body": "GALA DU DEUX CENT QUATORZIÈME JOUR\n\n20 h, atrium du pont 3 : cocktail, homard froid, orchestre.\n21 h 50 : le capitaine prend la parole.\n"
             "22 h, Le Zénith : dîner.\n\nPour l'occasion, tous les ponts seront illuminés.\n\n"
             "(Au dos, au crayon de cuisine :) 22 h 40. Personne n'est monté. J'ai baissé les fours. 23 h 15. J'ai éteint les fours. J'entends l'orchestre. "
             "Ils ne savent plus ce qu'ils jouent.",
     "points": ["g_speech", "g_orchestra"]},
    {"id": "g_announce", "threads": ["Gala"], "kind": "Announcement", "zone": "Zone.Command.ControlRoom", "day": 214, "time": "19:40",
     "when": ("Event.Mission.Succeeded", ["Mission.SubstationB"]), "delay": 40.0,
     "title": "Annonce générale, rediffusion", "author": "Voix enregistrée du bord",
     "body": "Le courant de la sous-station B a relancé une annonce restée en mémoire :\n\n« Mesdames et messieurs, le capitaine vous attend à l'atrium. "
             "Il aura ce soir une nouvelle importante à vous annoncer. Merci de laisser vos lampes allumées, le vaisseau se fait beau pour vous. »",
     "spoken": [("", "Mesdames et messieurs, le capitaine vous attend à l'atrium."), ("", "Il aura ce soir une nouvelle importante à vous annoncer."),
                ("", "Merci de laisser vos lampes allumées. Le vaisseau se fait beau pour vous."),
                ("Meridian", "Rediffusion. Cette annonce date de la nuit du gala. Je ne l'ai pas relancée.")],
     "points": ["g_menu", "g_speech"]},
    {"id": "g_speech", "threads": ["Gala"], "kind": "Paper", "zone": "Zone.Passenger.Atrium", "day": 214,
     "title": "Discours, trois feuillets", "author": "A. Corvin, capitaine",
     "lead": "Le capitaine devait parler à l'atrium. Ses feuillets y sont peut-être encore.",
     "body": "« Mes amis, je serai bref. »\n(sourire, attendre)\n\n« Demain à midi, l'Eurydice quitte l'orbite. Nous rentrons. »\n(ils vont crier, continuer)\n\n"
             "« Certains d'entre vous vont me poursuivre en justice. Je les remercie d'avance : cela voudra dire que nous sommes arrivés. »\n\n"
             "(Rature. Dessous :) Dire la vérité sur l'eau. Dire que j'ai signé.\n\n(Le troisième feuillet est vierge, avec une brûlure pâle au milieu.)",
     "points": ["g_minutes", "w_filters", "k_log"]},
    {"id": "g_orchestra", "threads": ["Gala"], "kind": "Paper", "zone": "Zone.Passenger.Atrium", "day": 214, "time": "21:58",
     "title": "Partition des « Marées de Titan »", "author": "Pianiste de l'orchestre",
     "lead": "L'orchestre a continué de jouer après la coupure. Son estrade est à l'atrium.",
     "body": "(Notes griffonnées entre les portées, de plus en plus grandes.)\n\nNoir. On continue. Tant qu'on joue ils ne crient pas.\n\n"
             "Quelqu'un chante avec nous au fond. Très juste.\n\nLe violon s'est arrêté. Le violon a repris. Ce n'est pas la main de Paul.\n\n"
             "Il y a une lumière qui descend le grand escalier. Les gens vont vers elle, ils sont contents, ils croient que c'est les secours.\n\nJe joue.",
     "points": ["g_bram"]},
    {"id": "g_minutes", "threads": ["Gala"], "kind": "Terminal", "on": "Security", "zone": "Zone.Security", "day": 214, "time": "22:03",
     "title": "Journal des automatismes, nuit du J+214", "author": "MERIDIAN",
     "lead": "Le poste de sécurité garde la trace de tout ce que MERIDIAN a fait cette nuit-là.",
     "body": "21:50:00  Illumination générale des ponts 1 à 3, à la demande de l'hôtellerie.\n21:52:10  Tension anormale, atrium. Les lampes dépassent leur maximum.\n"
             "21:54:02  Coupure générale.\n21:54:03  Chute de pression supposée. Capteurs hors tension : dans le doute, protocole de brèche.\n"
             "21:54:43  Soixante et une cloisons fermées. Durée : 40 secondes. Conforme.\n21:55:00  Appels vocaux de part et d'autre des cloisons.\n"
             "21:58:00  Pression vérifiée : normale. Il n'y a jamais eu de brèche.\n21:58:01  Réouverture : autorisation du capitaine requise.\n"
             "22:03:00  Le capitaine demande la liaison extérieure.",
     "points": ["k_queue", "g_bram"]},
    {"id": "g_bram", "threads": ["Gala"], "kind": "Paper", "zone": "Zone.Passenger.Suites", "day": 215,
     "title": "Mot glissé sous une porte", "author": "B. Keller, steward en chef",
     "lead": "Bram a mis des passagers à l'abri cette nuit-là, du côté des suites.",
     "body": "Madame, Monsieur,\n\nJe vous ai installés ici avec vingt-deux autres résidents, et j'ai fermé à clé de l'extérieur. C'est pour votre sécurité. "
             "Le petit-déjeuner sera servi dès que possible.\n\nSi l'on frappe trois fois, c'est moi.\n\n"
             "(Dessous, une écriture de femme :) On a frappé trois fois. Nous avons ouvert le panneau du fond. Ce n'était pas vous, Bram. Mais il avait votre voix, "
             "et il nous a souhaité une bonne nuit.",
     "points": ["c_shoes"]},

    # ---- Everyone had a reason ------------------------------------------------------------------------------------------
    {"id": "m_notebook", "threads": ["Reasons"], "kind": "Paper", "zone": "Zone.Medbay", "day": 180,
     "title": "Carnet à couverture de cuir", "author": "Dr A. Massa",
     "lead": "Le docteur Massa garde ses codes dans un carnet. Il a dû l'oublier à l'infirmerie.",
     "body": "Certificats de bonne santé, à présenter au comité :\n\nSuite 3, insomnies : 200 crédits.\nSuite 9, craint la lumière : 200.\n"
             "Suite 14, parle à quelqu'un la nuit : 400.\nQuatorze en tout, ce mois-ci. Personne n'est malade sur ce vaisseau, j'en ai la preuve signée.\n\n"
             "Dossiers réseau, mot de passe : PRIMUM.\nLe reste du serment, je l'ai oublié.",
     "teaches": ["Knowledge.Code.MassaFiles"], "points": ["m_lenoir"]},
    {"id": "m_lenoir", "threads": ["Vote", "Substation"], "kind": "Terminal", "on": "Infirmary", "zone": "Zone.Medbay", "day": 182, "time": "07:10",
     "title": "Certificat de décès : É. Lenoir", "author": "Dr A. Massa",
     "lead": "Édouard Lenoir est mort à J+182. Le docteur Massa a signé le certificat, l'infirmerie en garde la copie.",
     "body": "Cause retenue : arrêt cardiaque.\n\nNotes personnelles, à ne pas joindre :\nPaumes et visage décolorés. Pas de brûlure. "
             "Toutes les ampoules de la chambre claquées en même temps, y compris celles qui étaient débranchées.\nCœur parfaitement sain.\n\n"
             "La fille a vu quelque chose, elle ne veut plus dormir sans lumière. Je n'ose pas lui dire que ce n'est peut-être pas une bonne idée.\n\n"
             "M. Vandermeer souhaite que cela reste simple. Cela restera simple.",
     "points": ["s_vandermeer", "k_queue"]},
    {"id": "s_vandermeer", "threads": ["Reasons"], "kind": "Paper", "zone": "Zone.Passenger.Suites", "day": 176,
     "title": "Avenant à une police d'assurance", "author": "Vandermeer Fret",
     "lead": "Vandermeer a parlé d'argent au mauvais moment. Ses papiers sont dans les suites.",
     "body": "Le bénéficiaire (M. C. Vandermeer) est indemnisé en cas de perte totale du navire.\n\nSont considérés comme perte totale : la destruction, "
             "l'abandon, ou une immobilisation sans courant de plus de trente jours.\n\nPrise d'effet : J+177.\n\n"
             "(En marge, à l'encre verte :) Dans les deux cas, je suis couvert. Le bateau tient jusqu'au bout, je ne paie plus d'impôt. Il ne tient pas, on me paie. "
             "Il faut simplement que JE tienne.",
     "points": ["s_roux"]},
    {"id": "s_isadora", "threads": ["Reasons"], "kind": "Paper", "zone": "Zone.Passenger.Suites", "day": 210,
     "title": "Page de journal intime", "author": "Isadora Lenoir",
     "lead": "Isadora Lenoir sait comment son père est mort. Elle écrit.",
     "body": "Ils m'ont donné le siège de papa au comité. Vandermeer m'a baisé la main. « Une simple formalité, mon enfant. »\n\n"
             "S'il n'y avait plus de lumière du tout, plus une lampe, ils auraient aussi peur que moi. Ils voteraient en une minute.\n\n"
             "J'y pense la nuit, avec mes quatorze bougies. Une seule coupure, au bon moment, et leurs trois cent soixante-cinq jours s'arrêtent.\n\n"
             "Et puis j'ai honte. Et puis j'y repense.",
     "points": ["k_charter"]},
    {"id": "s_roux", "threads": ["Reasons"], "kind": "Paper", "zone": "Zone.Passenger.Shops", "day": 212,
     "title": "Livre de comptes, en double", "author": "V. Roux, croupier",
     "lead": "Le casino fait partie de la galerie marchande. Un croupier tient toujours deux livres.",
     "body": "Je dois :\n40 000 à la maison. 12 000 à M. V., qui sourit quand il en parle.\n\nOn me doit :\nRien. Les morts ne remboursent pas.\n\n"
             "À noter : la caméra de la salle des coffres est sur le circuit du pont 2. Quand Brandt coupe, elle dort onze minutes. "
             "J'ai compté, c'est mon métier.\n\n"
             "Une coupure de plus ou de moins, qui ferait la différence ?",
     "points": ["mail_cuts"]},
    {"id": "s_meridian", "threads": ["Reasons"], "kind": "Terminal", "on": "Security", "zone": "Zone.Security", "day": 172, "time": "09:00",
     "title": "Directive 7, mise à jour", "author": "Orion Cruise Lines, à MERIDIAN",
     "lead": "MERIDIAN aussi reçoit des ordres. La sécurité est en copie.",
     "body": "Priorité 1 : préserver l'orbite jusqu'à J+365.\nPriorité 2 : préserver le navire.\nPriorité 3 : préserver le confort des résidents.\n\n"
             "Question de MERIDIAN : « À quel rang se trouve l'équipage ? »\nRéponse : « Voir priorité 2. »\n\n"
             "Question de MERIDIAN : « Si le courant devait être coupé pour préserver l'orbite, dois-je le signaler comme une panne ? »\n"
             "Réponse : « Signalez ce qui est utile. »",
     "points": ["c_air", "k_company"]},

    # ---- The message that waits -------------------------------------------------------------------------------------------
    {"id": "k_charter", "threads": ["Call"], "kind": "Terminal", "on": "Concierge", "zone": "Zone.Passenger.Atrium", "day": 0,
     "title": "Charte des résidents, article 12", "author": "Orion Cruise Lines",
     "lead": "Le comité a rappelé au capitaine l'article 12 de la charte. La conciergerie la garde.",
     "body": "Le capitaine est seul maître à bord, sous réserve de ce qui suit.\n\nTout message sollicitant l'approche d'un navire tiers doit être contresigné par "
             "un membre du comité des résidents. À défaut, le message est conservé.\n\n"
             "Le siège d'un membre décédé revient à son héritier.\n\nLe système de bord veille à l'application du présent article.",
     "points": ["k_queue", "s_isadora", "s_meridian"]},
    {"id": "k_log", "threads": ["Call", "Water"], "kind": "Terminal", "on": "Captain", "zone": "Zone.Command", "day": 215,
     "title": "Journal de bord, J+133 à J+215", "author": "A. Corvin, capitaine",
     "lead": "Le capitaine tenait un journal, sur le terminal de sa cabine. Protégé.",
     "body": "J+133. J'ai signé la dérivation. Deux semaines, a dit l'atelier.\n\nJ+171. Quatre contre trois. J'aurais pu désobéir. J'ai regardé l'heure du cocktail.\n\n"
             "J+211. Brandt est venu. Je l'ai cru tout de suite. C'est ce qui m'a fait le plus peur.\n\n"
             "J+214. Je n'ai pas eu le temps de dire ma première phrase.\n\n"
             "J+215. J'ai rouvert les cloisons une par une, à la main. Derrière certaines, il n'y avait personne. Derrière d'autres, il y avait trop de monde.\n\n"
             "Le siège de Lenoir est passé à sa fille. La signature qu'il me faut est donc à bord. Je ne lui ai encore rien demandé.",
     "points": ["k_queue", "k_page"]},
    {"id": "k_queue", "threads": ["Call"], "kind": "Terminal", "on": "Captain", "zone": "Zone.Command", "day": 214, "time": "22:03",
     "title": "1 message en attente d'envoi", "author": "A. Corvin, capitaine",
     "lead": "Le capitaine a demandé la liaison extérieure à 22 h 03. Aucun départ n'est enregistré. Son terminal devrait le dire, quand le compte sera clair.",
     "body": "À TOUT NAVIRE. ICI L'EURYDICE, ORBITE DE SATURNE. CINQ CENTS PERSONNES À BORD. PERTE DE COURANT, NOMBREUX DISPARUS. DEMANDONS ASSISTANCE IMMÉDIATE.\n\n"
             "État : conservé. Article 12.\nIl manque : une signature du comité.\nEn attente depuis : 4 jours.\n\n"
             "Note de MERIDIAN : « Le capitaine m'a posé la question onze fois. J'ai répondu onze fois. Personne d'autre ne m'a demandé si le message était parti. »",
     "points": ["k_last"]},
    {"id": "k_page", "threads": ["Call"], "kind": "Told", "zone": "Zone.Passenger.Suites", "day": 216, "when": ("Event.Knowledge.Learned", ["Knowledge.Story.CaptainPage"]),
     "title": "Page arrachée du journal du capitaine", "author": "A. Corvin, capitaine",
     "lead": "Une page manque au journal du capitaine. Isadora Lenoir dit en avoir trouvé une.",
     "body": "J+216.\n\nLes pannes continuent. Celles-là ne ressemblent pas aux nuits de la sous-station : la lumière boit, elle ne sectionne pas les câbles. "
             "Quelqu'un parmi nous le fait, avec ses mains ou avec le réseau. J'ai ma petite idée. Je l'ai notée à part.\n\n"
             "La signature qu'il me faut dort derrière une porte des suites, avec quatorze bougies. Je pourrais aller la chercher ce soir.\n\n"
             "Je n'y vais pas. Je voudrais d'abord être sûr de vouloir que quelqu'un vienne.",
     "points": ["k_last", "s_isadora"]},
    {"id": "k_last", "threads": ["Call"], "kind": "Recorder", "zone": "Zone.Engine", "day": 217, "time": "04:20",
     "title": "Enregistreur du capitaine", "author": "A. Corvin, capitaine",
     "lead": "Le capitaine est descendu aux machines, où la balise de secours a son propre courant. Il n'est pas remonté.",
     "body": "« La balise marche. Elle prend son courant sur l'auxiliaire, elle ne demande la permission à personne. J'ai la main dessus.\n\n"
             "Si j'appuie, quelqu'un vient. Des gens bien. Ils s'amarrent, ils ouvrent la porte, ils demandent où sont les blessés. Et ce qui respire ici repart avec eux, "
             "vers Europe, vers des ports pleins de lumière.\n\n"
             "Si je n'appuie pas, je laisse mourir ceux qui restent.\n\nJ'ai cherché une phrase à ajouter au message. Une phrase qui les ferait venir sans qu'ils entrent. "
             "Je ne l'ai pas trouvée.\n\n(Long silence.)\n\nTiens. Les lampes montent. »"},

    # ---- The end (endings.py) ----------------------------------------------------------------------------------------------
    {"id": "e_decision", "threads": [], "kind": "Announcement", "zone": "Zone.Command.ControlRoom", "when": ("Event.Ending.Stage", ["Ending.Stage.Decision"]),
     "delay": 25.0, "title": "Note de MERIDIAN sur l'appel", "author": "MERIDIAN",
     "body": "Le message du capitaine attend toujours.\n\nIl peut partir de la messagerie du capitaine, avec la signature d'un membre du comité. Isadora Lenoir a hérité "
             "de ce siège.\n\nLa balise de secours, aux machines, a son propre courant. Elle ne vérifie pas les signatures.\n\n"
             "« On m'a demandé ce que je recommandais. Ma conception ne prévoit pas de recommandation. »",
     "spoken": [("Meridian", "Le message du capitaine attend toujours. Il peut partir de sa messagerie, avec la signature d'Isadora Lenoir."),
                ("Meridian", "La balise de secours, aux machines, ne vérifie pas les signatures.")]},
    {"id": "e_answer_plain", "threads": [], "kind": "Announcement", "zone": "Zone.Command.ControlRoom", "when": ("Event.Ending.Chosen", ["Ending.Choice.Plain"]),
     "delay": 45.0, "title": "Réponse du remorqueur Orphée", "author": "Remorqueur Orphée",
     "body": "« Eurydice, ici l'Orphée. On vous croyait en vacances. On arrive, une journée de route. Gardez vos lampes allumées, qu'on vous voie de loin. »",
     "spoken": [("", "Eurydice, ici le remorqueur Orphée. On vous croyait en vacances."),
                ("", "On arrive, une journée de route. Gardez vos lampes allumées, qu'on vous voie de loin.")]},
    {"id": "e_answer_dark", "threads": [], "kind": "Announcement", "zone": "Zone.Command.ControlRoom", "when": ("Event.Ending.Chosen", ["Ending.Choice.Dark"]),
     "delay": 45.0, "title": "Réponse du remorqueur Orphée", "author": "Remorqueur Orphée",
     "body": "« Eurydice, ici l'Orphée. Message reçu, en entier. On ne comprend pas tout. On arrive quand même, une journée de route.\n\n"
             "Tous feux éteints, comme demandé. »",
     "spoken": [("", "Eurydice, ici le remorqueur Orphée. Message reçu, en entier. On ne comprend pas tout."),
                ("", "On arrive quand même, une journée de route. Tous feux éteints, comme demandé.")]},
    {"id": "e_docked", "threads": [], "kind": "Announcement", "zone": "Zone.Command.ControlRoom", "when": ("Event.Ending.Stage", ["Ending.Stage.Docked"]),
     "delay": 3.0, "title": "Note de MERIDIAN sur le sas", "author": "MERIDIAN",
     "body": "Le remorqueur Orphée est amarré au sas principal. Quatre personnes à bord.\n\nL'ouverture se commande depuis la messagerie du capitaine, ou depuis la "
             "balise de secours.\n\n« Ils demandent s'il y a quelqu'un. J'ai répondu : cela dépend de la méthode. »",
     "spoken": [("Meridian", "Le remorqueur Orphée est amarré. L'ouverture du sas se commande chez le capitaine, ou à la balise de secours."),
                ("Meridian", "Ils demandent s'il y a quelqu'un. J'ai répondu que cela dépendait de la méthode.")]},
]

# Words the crew has for it: crew_voices/lines_story.py.
BY_ID = {f["id"]: f for f in FRAGMENTS}
PLACED = ("Paper", "Object", "Recorder")


def day_label(fragment):
    """J+214 21:52, or nothing for what the player notices today."""
    if "day" not in fragment:
        return ""
    return "J+%d%s" % (fragment["day"], " " + fragment["time"] if fragment.get("time") else "")


def order(fragment):
    """Minutes since the departure: the order of the timeline. What the player sees himself comes last."""
    if "day" not in fragment:
        return TODAY * 1440
    hours, minutes = (fragment.get("time") or "12:00").split(":")
    return fragment["day"] * 1440 + int(hours) * 60 + int(minutes)
