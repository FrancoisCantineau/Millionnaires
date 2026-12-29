"""Shortcuts, creatures, the light, the silences. How to write a line: see book.py.

The light (La Veilleuse) has no name in the game: nobody ever names it here. The first lines about it must
teach: it comes for the current and the lamps, the dark is the way out.
"""

LINES = {
    # ------------------------------------------------------------------------------------------
    # Shortcuts. Some already have a line of their own when they open: these come after.
    # ------------------------------------------------------------------------------------------
    "Shortcut.Spotted": [
        "Mara: Il y a un passage, là ? Repérez comment il s'ouvre. Souvent, c'est de l'autre côté.",
        "Mara: Ça figure sur mes vieux plans. Barré au crayon. Quelqu'un devait avoir une raison.",
        "Ilya: Un raccourci fermé, c'est un raccourci qui attend. On le note.",
        "Theo: C'est un passage de service. J'y ai fait passer un piano, une fois. Un petit.",
        "Bram: Le personnel passait par là pour ne pas croiser les passagers. Nous étions invisibles. J'en étais fier.",
        "Nadia: Itinéraire de délestage. Fermé pour l'instant, mais je le mets sur la carte.",
        "Meridian: Passage référencé. Fermé de l'intérieur, à une date que je n'ai pas.",
    ],
    "Shortcut.Open": [
        "Ilya: Un couloir de moins à surveiller. Ou un de plus. On verra à l'usage.",
        "Theo: Donc on peut rentrer plus vite. C'est la meilleure nouvelle depuis le yaourt.",
        "Nadia: Nouvelle route ouverte. J'efface l'ancienne ? Non. On garde toujours une déroute.",
        "Sofia: Ça fait moins de chemin à porter les gens. Oui, c'est à ça que je pense.",
        "Mara: Ça s'ouvre pour nous, ça s'ouvre pour le reste. Mais ça s'ouvre. Bien.",
        "Meridian: Plan mis à jour. Le vaisseau est un peu plus petit.",
        ("tense", "Ilya: Passage ouvert. Je mets quelqu'un à écouter de ce côté-ci."),
        ("break", "Theo: Une porte de plus. Une porte de plus par où ça peut entrer."),
        ("to=crew", "Mara: Bien vu, {Listener}. On t'attendra par là, maintenant."),
    ],
    "Shortcut.Open @Shortcut.Base.ServiceDoor": [
        ("aside", "Theo: Il y avait une porte là ? Derrière mon étagère ? | Mara: Depuis toujours. | Theo: Je dors contre cette étagère !"),
        "Ilya: Une deuxième entrée chez nous. Je dors devant. Ce n'est pas négociable.",
    ],
    "Shortcut.Open @Shortcut.Service.KitchenDuct": [
        "Theo: Le conduit des cuisines ? Il passe derrière mes étagères à épices. Ça doit sentir le cumin jusque dans les gaines.",
    ],
    "Shortcut.Open @Shortcut.Service.StageDuct": [
        "Bram: Sous la scène ! La dernière représentation s'est arrêtée au deuxième acte. Les décors attendent encore le troisième.",
    ],
    "Shortcut.Open @Shortcut.Service.CargoDuct": [
        "Nadia: De la soute aux gaines sans passer par le grand noir. J'aurais tué pour ça à l'époque.",
    ],
    "Shortcut.Open @Shortcut.Cargo.CoolantDuct": [
        "Mara: Le conduit de refroidissement ? Il y a de quoi y laisser la peau des mains. Des gants, toujours.",
    ],
    "Shortcut.Open @Shortcut.Engine.FreightElevator": [
        "Theo: Un monte-charge qui marche. Je pourrais y mettre un fauteuil et ne plus jamais bouger.",
        "Ilya: Il s'entend sur trois ponts, cet engin. On ne l'appelle pas pour rien.",
    ],
    "Shortcut.Open @Shortcut.Technical.NozzleGallery": [
        "Mara: La galerie des tuyères. Personne n'y passait plus de quelques minutes. On ne s'y assoit pas.",
    ],
    "Shortcut.Open @Shortcut.Suites.DropLadder": [
        "Bram: L'échelle de secours des suites ! Trente exercices d'évacuation, et personne n'a jamais voulu la descendre.",
    ],
    "Shortcut.Open @Shortcut.Quarters.GardenHatch": [
        "Sofia: On peut remonter par le jardin ? J'y ai enterré un poisson rouge. Ne marchez pas trop à gauche.",
    ],
    "Shortcut.Open @Shortcut.Quarters.KitchenHatch": [
        "Theo: La trappe de la cuisine des quartiers ! Je croyais que c'était un placard. J'ai rangé des choses dedans.",
    ],
    "Shortcut.Open @Shortcut.Quarters.InfirmaryBackDoor": [
        "Sofia: La porte arrière de l'infirmerie. C'est par là que je sortais pleurer. Maintenant on y rentrera.",
    ],
    "Shortcut.Open @Shortcut.Quarters.LaundryDoor": [
        "Bram: Par la laverie ! Il y a encore des draps propres, si on ne regarde pas trop les autres.",
    ],
    "Shortcut.Open @Shortcut.Quarters.GreenhouseLadder": [
        "Sofia: L'échelle de la petite serre. Elle grinçait, avant. Elle ne grince plus ? C'est presque dommage.",
    ],
    "Shortcut.WrongSide": [
        "Mara: Barré de l'autre côté. Il faudra faire le tour, au moins une fois.",
        "Ilya: Inutile de forcer. On note, on contourne.",
        "Theo: C'est toujours de l'autre côté. Toute ma vie, c'est de l'autre côté.",
        "Nadia: Mauvais sens de piste. On reviendra par l'autre bout.",
        "Meridian: Cette porte ne s'ouvre pas d'ici. Quelqu'un a préféré l'autre côté.",
    ],

    # ------------------------------------------------------------------------------------------
    # Creatures: the crew hears them through the microphone, or sees the player's lamp stop.
    # ------------------------------------------------------------------------------------------
    "Threat.Seen": [
        "Ilya: Plus un geste. Pas de lampe dans les yeux. Ça décide, là.",
        "Sofia: Votre souffle a changé. Il y a quelque chose, c'est ça ? Ne répondez pas.",
        "Mara: J'entends deux respirations dans votre micro.",
        "Theo: Pourquoi on ne parle plus ? Ah. Ah, d'accord. Je ne parle plus.",
        "Nadia: Contact. On garde ses distances et une sortie dans le dos.",
        "Bram: Si c'est un passager, il ne répondra pas à son nom. J'ai essayé.",
        "Meridian: Je détecte une seconde source de chaleur. Elle ne figure pas au rôle d'équipage.",
        ("break", "Ilya: Reculez."),
        ("break", "Sofia: Non, non, non. Reculez. Doucement. Reculez."),
        ("break", "Theo: C'est là, hein ? C'est là. Je vais vomir."),
        ("to=crew", "Ilya: {Listener}. Tu respires par la bouche, tu recules d'un pas, tu écoutes."),
    ],
    "Threat.Lure": [
        "Sofia: J'ai entendu une voix, dans votre micro. Ce n'était aucun de nous.",
        "Ilya: Ce bruit, c'est pour vous. On n'y va pas.",
        "Mara: Ça, ce n'est pas le vaisseau. Je connais tous ses bruits. Celui-là est imité.",
        "Theo: On a appelé, là ? Personne n'a appelé, ici. On est tous assis. On se regarde.",
        "Nadia: C'est comme ça que ça m'a gardée enfermée. Des bruits polis derrière la porte.",
        "Bram: J'ai cru reconnaître un de mes passagers. Il demandait un verre d'eau. N'y allez pas.",
        ("break", "Sofia: C'était la voix de Lina. Ce n'est pas possible. Dites-moi que ce n'est pas possible."),
    ],
    "Threat.Frozen": [
        "Mara: Ça s'est arrêté ? Dans la lumière ? Alors ne baissez pas la lampe.",
        "Ilya: Ça ne bouge plus dans le faisceau. On garde le faisceau dessus et on recule.",
        "Nadia: Projecteur dessus. Tant que c'est éclairé, c'est une statue. Je n'aime pas les statues.",
        "Theo: Donc il suffit de le regarder pour toujours. Parfait. Très pratique.",
    ],
    "Threat.Lost": [
        "Ilya: Silence depuis un moment. On repart, sans courir.",
        "Sofia: Votre cœur redescend. Je l'entends presque. Attendez encore un peu.",
        "Theo: C'est parti ? Vraiment parti, ou parti comme un chat ?",
        "Mara: Ça s'éloigne dans les gaines. Vers le bas. Allez-y maintenant.",
        "Nadia: Écho perdu. Profitez-en, ça ne dure jamais.",
        "Bram: Je crois que le couloir est de nouveau à nous. Je dis « je crois » par honnêteté.",
        "Meridian: La seconde source de chaleur est sortie de portée. Elle n'a pas ralenti.",
        ("break", "Ilya: C'est parti. Pour l'instant."),
        ("break", "Theo: J'ai mordu ma manche. Tout le long. J'ai mordu ma manche."),
        ("to=crew", "Sofia: {Listener} ? Tape deux fois sur le micro si tu m'entends. Merci. Merci."),
    ],
    "Threat.Wounded": [
        "Ilya: Blessé et en fuite. C'est le moment où ils sont le plus dangereux. On ne suit pas.",
        "Sofia: Ça criait presque comme quelqu'un. Presque.",
        "Mara: Ça se réfugie dans les gaines. Ça va laisser des traces. Je nettoierai. Un jour.",
        "Theo: Ça saigne ? Donc c'est vivant. Je ne sais pas si ça me rassure.",
    ],
    "Threat.Killed": [
        "Ilya: Un de moins. On vérifie. On vérifie toujours.",
        "Theo: Mort mort ? Avec certitude ? Je demande pour toute la pièce.",
        "Sofia: Regardez ses mains, si vous osez. Dites-moi si ce sont des mains.",
        "Mara: Ne restez pas à côté. Les autres viennent voir. Ils viennent toujours voir.",
        "Nadia: Cible au sol. Belle visée. Maintenant, on change d'endroit.",
        "Bram: Il portait un badge ? Non. Ne regardez pas. Je préfère ne pas savoir.",
        "Meridian: Une source de chaleur en moins. La masse organique à bord, elle, n'a pas diminué.",
        ("break", "Ilya: Bien. Encore combien ?"),
        ("break", "Sofia: Ça avait une alliance. Sur l'image, ça avait une alliance."),
        ("to=crew", "Ilya: Propre, {Listener}. Je te dois un entraînement de moins."),
    ],
    "Nest.Discovered": [
        "Mara: Ça s'est installé dans mes cloisons. Chez moi. Brûlez-moi ça.",
        "Sofia: C'est chaud, un nid ? Alors ça couve. Ne touchez rien à mains nues.",
        "Ilya: Un nid. Feu, explosif, ou lumière forte. Et une sortie prévue avant.",
        "Theo: Je ne veux pas de description. Si, un peu. Non. C'est gros comment ?",
        "Bram: C'était la lingerie, ici. On y pliait les serviettes en forme de cygne.",
        "Meridian: Formation organique non répertoriée. Elle est reliée au réseau d'eau.",
    ],
    "Nest.Destroyed": [
        "Mara: Bien. Le métal va refroidir. Il était à trente-sept degrés, ce mur.",
        "Ilya: Nid détruit. Ils vont en vouloir à quelqu'un. On bouge.",
        "Theo: Ça sent jusqu'ici par la ventilation. On dirait... Non. Je suis cuisinier, je ne finirai pas cette phrase.",
        "Nadia: Zone dégagée. Un coin de vaisseau qui redevient à nous.",
        "Sofia: Lavez tout ce qui a été éclaboussé. Tout. Deux fois.",
    ],
    "Growth.Heart": [
        "Mara: J'ai senti le plancher se détendre. Tout le pont s'est détendu. C'était donc ça, le bruit.",
        "Sofia: Ça battait à soixante, comme quelqu'un qui dort. Et là, plus rien.",
        "Ilya: Le reste va faner. On attend, on ne traîne pas dessous.",
        "Theo: Il y avait un cœur ? Dans le mur ? Un cœur dans le mur. Très bien. Je vais m'asseoir.",
        "Meridian: Une pulsation parasite vient de disparaître de mes circuits. Je m'y étais habitué.",
    ],
    "Growth.Breach": [
        "Mara: Ça a percé un panneau. Le vaisseau change de plan sans nous demander.",
        "Nadia: Nouvelle ouverture dans une cloison. Rongée, pas découpée.",
        "Theo: Ça mange les murs, maintenant. Au moins, quelqu'un mange.",
        "Meridian: Une cloison ne figure plus à sa place. Je corrige le plan.",
    ],

    # ------------------------------------------------------------------------------------------
    # The light
    # ------------------------------------------------------------------------------------------
    "Apex.Stirring": [
        "Mara: Quelque chose tire sur le réseau. Pas une panne. Une panne, ça ne se déplace pas.",
        "Ilya: Les autres bestioles se sont tues d'un coup. Je n'aime pas ce qui les fait taire.",
        "Theo: Les ampoules ont toutes monté en même temps. Et puis redescendu. Comme une respiration.",
        "Meridian: Consommation sans consommateur. Je cherche.",
    ],
    "Apex.Near": [
        ("once w=6", "Mara: Vos lampes montent toutes seules, sur mon tableau. Ça vient vers le courant. Éteignez la vôtre. Éteignez tout !"),
        "Mara: C'est revenu dans votre zone. Coupez la lampe avant qu'elle ne vous désigne.",
        "Ilya: Plus une bestiole ne bouge autour de vous. Elles ont compris avant nous. Lampe éteinte, contre un mur.",
        "Sofia: Pour une fois, le noir est de votre côté. Fermez la lampe. Restez avec ma voix.",
        "Nadia: Black-out complet. Pas de feux, pas de balise. On laisse passer.",
        "Theo: Je n'aurais jamais cru dire ça : éteignez la lumière. S'il vous plaît, éteignez.",
        "Meridian: Surtension dans votre secteur. Je vous conseille de ne rien allumer. Je suis moi-même allumé. J'en suis conscient.",
        ("break", "Ilya: Lampe. Éteinte. Maintenant."),
        ("break", "Mara: Elle boit tout, elle boit tout le réseau. Éteignez, éteignez !"),
        ("to=crew", "Mara: {Listener}, éteins. Pas de lampe, pas de bruit. Ça passe, si on n'a rien à lui donner."),
        ("to=crew", "Ilya: {Listener}. Lampe coupée. Tu comptes tes doigts dans le noir. Tu bouges quand ça s'éloigne."),
    ],
    "Apex.Manifested": [
        "Ilya: Il y a de la lumière au bout de votre couloir. Il n'y a pas de lampe au bout de votre couloir.",
        "Mara: C'est là. Ça suit ce qui brille. Laissez-lui une lampe allumée, et partez de l'autre côté.",
        "Sofia: Ne regardez pas dedans. Baissez les yeux, éteignez, marchez.",
        "Nadia: Les gaines ! Il n'y a pas de courant dans les gaines, ça n'y va pas !",
        "Theo: C'est beau, sur l'écran. C'est ça qui est affreux. C'est beau. Éteignez.",
        "Meridian: Je perds les caméras une par une. Elles ne tombent pas en panne. Elles sont vidées.",
        ("break", "Mara: Ne lui donnez rien. Rien du tout. Pas une étincelle."),
        ("break", "Theo: Éteignez, éteignez, éteignez."),
        ("to=crew", "Nadia: {Listener}, éteins tout et prends les gaines ! Ça ne va jamais dans les gaines !"),
    ],
    "Apex.Touched": [
        "Sofia: Votre signal a sauté. Vous avez froid, c'est ça ? Bougez les doigts. Avancez, on s'en occupera ici.",
        "Mara: Ça vous a pris le courant. Lâchez tout ce qui brille et courez vers le noir !",
        "Ilya: Vous êtes debout ? Alors on court. Loin des lampes.",
        ("break", "Sofia: Répondez. Répondez. Répondez."),
        ("to=crew", "Sofia: {Listener} ! Ton cœur a manqué un temps, je l'ai entendu ! Éloigne-toi des lampes !"),
        ("to=crew", "Ilya: {Listener}. Debout. Vers le noir. Cours."),
    ],
    "Apex.Drank": [
        "Mara: Ça vient d'avaler une lampe. Tant que ça boit, ça ne vous regarde pas. Filez.",
        "Ilya: Ça mange. Profitez-en. Pas de lampe, pas de détour.",
        "Theo: Elle a mangé l'ampoule. Pardon. Il fallait que quelqu'un le dise.",
        "Meridian: Une source vidée. La suivante sera la plus vive.",
    ],
    "Apex.Left": [
        "Mara: Le réseau se repose. C'est parti. Attendez encore un peu avant de rallumer.",
        "Ilya: J'entends de nouveau les bestioles. Je n'aurais jamais cru que ça me ferait plaisir.",
        "Sofia: C'est fini. On peut rallumer. Doucement, pour les yeux. Et pour moi.",
        "Theo: On a tenu une bougie éteinte tout le long, ici. Par solidarité.",
        "Nadia: Ciel dégagé. Rallumez les feux, un seul d'abord.",
        "Meridian: Tension nominale. Je compte ce qui me manque.",
        ("break", "Mara: Ça reviendra. Ça a trouvé le chemin. Ça reviendra."),
        ("break", "Ilya: Parti. On ne reste pas là."),
    ],

    # ------------------------------------------------------------------------------------------
    # What the player carries
    # ------------------------------------------------------------------------------------------
    "Flashlight.Low": [
        "Mara: Votre lampe faiblit, je l'entends au grésillement. Gardez ce qui reste pour ce qui compte.",
        "Ilya: Batterie basse. On marche au souvenir, on allume aux angles.",
        "Theo: Le noir, ce n'est que de la lumière qui a faim. Je ne sais pas pourquoi j'ai dit ça.",
        "Nadia: Réserve de carburant. Faites court.",
        ("break", "Sofia: Pas la lampe. Pas maintenant. Il y a forcément une pile quelque part."),
        ("to=crew", "Mara: Ta lampe s'épuise, {Listener}. Éteins quand tu t'arrêtes."),
    ],
    "Weapon.Broken": [
        "Ilya: Arme hors service. Dommage. Les jambes, elles, marchent encore.",
        "Mara: Ramenez les morceaux. Avec deux cassées, j'en fais une qui presque marche.",
        "Theo: Il reste la discussion. Je plaisante. Courez.",
        "Sofia: Ça valait mieux que vos os. Continuez sans.",
        ("break", "Ilya: Cassée. Évidemment. Tout casse."),
    ],

    # ------------------------------------------------------------------------------------------
    # The radio has been silent for a while and the player is out there.
    # ------------------------------------------------------------------------------------------
    "Idle": [
        "Ilya: Contrôle radio. Rien à signaler ici. C'est bien, rien.",
        "Theo: Je peux parler, ou c'est un silence utile ? Bon. Je garde ça pour plus tard.",
        "Mara: Le vaisseau craque en refroidissant. Celui-là, c'est normal. Celui d'avant, non.",
        "Sofia: Je suis là. Pas besoin de répondre. Je suis là, c'est tout.",
        "Bram: J'ai retrouvé la liste des passagers. Je la lis tout bas. Il me semble que quelqu'un doit le faire.",
        "Nadia: Quand j'étais enfermée, je récitais mes procédures de décollage. Je vous les épargne. Dites-moi si vous changez d'avis.",
        "Meridian: Aucun changement. Je le signale parce que l'absence de signal vous inquiète.",
        "Meridian: J'ai compté les personnes en salle de commandes. J'ai recompté. Le premier résultat était le bon.",
        "Meridian: Une porte s'est ouverte, pont des suites. Je n'ai ouvert aucune porte.",
        ("calm aside", "Theo: Ni oui ni non ? | Ilya: Non. | Theo: Perdu."),
        ("calm aside", "Theo: Si tu pouvais manger une seule chose, là, tout de suite ? | Mara: Du silence. | Theo: En sauce ?"),
        ("calm aside", "Sofia: Tu dors quand, Ilya ? | Ilya: Quand quelqu'un d'autre ne dort pas."),
        ("calm aside", "Bram: Il y avait un orchestre, le premier soir. | Theo: Ils jouaient quoi ? | Bram: Ils jouaient bien."),
        ("calm aside", "Nadia: On voit Saturne, de la petite fenêtre. | Mara: Et alors ? | Nadia: Alors rien. Elle s'en fiche. Ça repose."),
        ("calm aside", "Mara: Tu entends ? | Ilya: Non. | Mara: Moi non plus. Elle ne fait jamais aussi peu de bruit."),
        ("tense aside", "Sofia: Qui a bougé la chaise ? | Theo: Personne n'a bougé la chaise. | Sofia: Elle était de l'autre côté."),
        ("tense aside", "Theo: On est combien, dans la pièce ? | Ilya: Ne recommence pas. | Theo: Je demande, c'est tout."),
        ("tense", "Ilya: Quelqu'un a frappé à notre porte. Trois coups. On n'a pas ouvert. On ne vous le dit que si vous comptiez frapper."),
        ("tense", "Theo: Les tuyaux font un bruit de gorge. Mara dit que c'est l'eau. Mara a dit ça très vite."),
        ("tense", "Mara: J'ai mis la main sur la cloison. Elle était tiède. Elle n'a aucune raison d'être tiède."),
        ("tense", "Sofia: J'ai fait l'appel ce matin. Tout le monde a répondu. Une fois de trop."),
        ("break", "Ilya: Toujours là ? Bien."),
        ("break", "Theo: J'ai arrêté de faire des blagues. Personne n'a remarqué. C'est peut-être mieux."),
        ("break", "Sofia: Frotter jusqu'aux coudes. Rincer. Recommencer. Il n'y a plus d'eau. Frotter quand même."),
        ("break", "Bram: Bienvenue à bord du plus beau navire de la compagnie. Les sorties se trouvent... Les sorties..."),
        ("break", "Mara: Elle me parle, maintenant. Avant, c'était moi qui lui parlais."),
        ("break", "Nadia: Je compte les lumières qui restent. Je recommence quand j'arrive au bout. J'arrive au bout de plus en plus vite."),
        ("to=crew", "Theo: {Listener} ? Rien. Je voulais juste dire ton nom à quelqu'un."),
        ("to=crew", "Mara: Ta chaise est vide, {Listener}. Personne ne s'assoit dessus. C'est idiot. Reviens t'asseoir dessus."),
    ],
    "Idle @Mission.SubstationB": [
        "Mara: Les relais de la B font la taille d'un homme. Dans le noir, on les prend pour autre chose. Dans le noir, je les saluais.",
        "Ilya: Pont technique : si on entend de l'eau, c'est une fuite. Si on entend quelqu'un marcher dans l'eau, c'est autre chose.",
    ],
    "Idle @Mission.Ventilation": [
        "Theo: Quand l'air ne bouge pas, on s'entend penser. Je découvre. Je n'aime pas.",
        "Bram: Je rangeais les chaussures devant les cabines, par paires. Il en manque toujours une, maintenant.",
    ],
    "Idle @Mission.Smoke": [
        "Theo: Sofia me demande pourquoi je suis debout sur une chaise. C'est par rapport au tuyau. Je ne peux pas l'expliquer.",
        "Mara: Petite, je passais dans des gaines plus étroites. Mon père tenait la corde. Là, c'est nous, la corde.",
    ],
    "Idle @Mission.ColdStorage": [
        "Theo: On a compté les crochets, un jour, avec le chef. Trente-deux. Dites-moi s'il y en a trente-deux d'occupés. Non, ne dites rien.",
    ],
    "Idle @Mission.Freezer": [
        "Bram: Dans la soute, il y a une valise rouge qui bouge un peu. Elle bougeait déjà à l'embarquement. J'ai laissé passer.",
        "Nadia: La Pétrel est amarrée tout près de là. Si vous touchez sa coque en passant, dites-lui que j'arrive.",
    ],
    "Idle @Mission.Hydroponics": [
        "Sofia: Lina faisait pousser des lentilles sur du coton. Elle leur avait donné des prénoms. Une seule a survécu. Elle l'appelait Sofia.",
        "Theo: Le jardinier s'appelait Oswin. Il parlait aux tomates. S'il y est encore, il parle toujours aux tomates.",
    ],
    "Idle @Mission.Condensers": [
        "Mara: Aux machines, on se parlait par gestes. Trop de bruit. Si vous croisez quelqu'un qui vous fait signe, ne répondez pas trop vite.",
    ],
    "Idle @Mission.CargoHull": [
        "Nadia: Dehors, il fait moins cent quatre-vingts. Il y a la largeur d'une main entre vous et ça. Je dis ça pour l'ambiance.",
    ],
    "Idle @Mission.AuxEngine": [
        "Ilya: Je vais vous dire une chose que je ne dis pas. Si ça tourne mal, je viens. Voilà. Terminé.",
        "Theo: On s'est serrés autour du poste. Il y en a un qui tient le fil de l'antenne. C'est moi. Je ne bouge pas.",
        "Mara: J'ai un schéma du moteur sur les genoux et mon café froid dessus. Demandez ce que vous voulez.",
    ],
}
