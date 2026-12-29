"""What the crew says about the player's mission. How to write a line: see book.py."""

LINES = {
    # ------------------------------------------------------------------------------------------
    # Leaving the control room
    # ------------------------------------------------------------------------------------------
    "Mission.Departure": [
        "Ilya: Porte refermée derrière. Personne d'autre ne sort. Je compte les gens, pas les minutes.",
        "Sofia: Respirez lentement en marchant. Par le nez. Ça s'entend moins.",
        "Theo: Si on trouve quelque chose de comestible en route, je dis ça, je ne dis rien.",
        "Nadia: Tour de contrôle à piste : dégagée jusqu'au premier virage. Après, on navigue à l'oreille.",
        "Bram: La direction vous souhaite une agréable promenade. Pardon. L'habitude.",
        "Meridian: Départ enregistré. La porte de la salle de commandes reste sous ma surveillance.",
        ("calm", "Ilya: Radio claire. On reste dessus. | Theo: Moi aussi, je reste dessus. J'ai apporté une chaise."),
        ("calm aside", "Theo: Il fait froid, là-dehors ? | Mara: Il fait surtout noir, là-dehors."),
        ("tense", "Sofia: Ne coupez pas la radio. Même pour ne rien dire."),
        ("tense", "Theo: On a tiré à la courte paille pour savoir qui regardait la carte. J'ai perdu. Je regarde."),
        ("break", "Ilya: Allez. Vite."),
        ("break", "Sofia: Compresse, pansement, pression. Compresse, pansement... Pardon. Je vous écoute."),
        ("break", "Theo: Revenez, c'est tout. Revenez."),
        ("break", "Bram: Mesdames, messieurs, bienvenue à bord... Non. Non, excusez-moi. Partez."),
        ("break", "Nadia: Vous parlez quand vous voulez, moi je réponds, je réponds toujours, d'accord ?"),
        ("to=officer", "Ilya: Officier, règle simple : si ça ne bouge pas, on n'y touche pas. Si ça bouge non plus."),
        ("to=officer calm", "Mara: Je garde un œil sur vos voyants et l'autre sur la porte."),
        ("to=crew", "Mara: {Listener}, garde la ligne ouverte. Je préfère t'entendre râler que ne rien entendre."),
        ("to=crew", "Sofia: Fais attention à toi, {Listener}. Je n'ai plus beaucoup de fil."),
        ("to=crew me=Ilya", "Theo: On envoie Ilya. Bon. Je plains ce qu'il y a au bout du couloir."),
        ("to=crew me=Theo", "Ilya: Théo. Pas de blagues dans les couloirs. Tu les gardes pour le retour."),
        ("to=crew me=Mara", "Sofia: Mara, c'est nous qui t'écoutons, cette fois. C'est étrange, non ?"),
        ("to=crew me=Sofia", "Ilya: Sofia. Tu avances, tu t'arrêtes, tu écoutes. Le reste, tu sais déjà faire."),
        ("to=crew me=Nadia", "Theo: Nadia, tour de contrôle à Pétrel. J'ai toujours voulu dire ça."),
        ("to=crew me=Bram", "Mara: Bram, si tu croises un passager, tu ne t'excuses pas. Tu cours."),
        ("from=2", "Ilya: Même trajet que la dernière fois. Donc on change quelque chose. Toujours."),
        ("from=2", "Mara: Encore là-bas. Ce pont a quelque chose contre nous."),
        ("from=2", "Meridian: Vous êtes déjà passé par là. Vous n'êtes probablement pas la seule chose qui s'en souvienne."),
    ],
    "Mission.Departure @Mission.SubstationB": [
        ("calm", "Ilya: Pont technique. Un couloir, deux coudes, beaucoup de recoins. Épaule au mur."),
        ("once aside", "Theo: Elle a déjà sauté, cette sous-station ? | Mara: Jamais. Pas en douze ans."),
        "Meridian: La sous-station B n'a signalé aucun défaut avant la coupure. Je le précise, c'est tout.",
        "Sofia: L'air ne circule plus en bas. Si la tête tourne, on s'assoit. On ne force pas.",
        ("from=2", "Mara: Le relais B, encore. Cette fois je veux savoir ce qui l'use."),
        ("from=2", "Ilya: Retour à la sous-station. On sait où sont les recoins. Eux aussi."),
    ],
    "Mission.Departure @Mission.Ventilation": [
        "Theo: Trois registres fermés d'un coup. On dirait que quelqu'un a eu froid.",
        "Sofia: On manque déjà un peu d'air, ici. Ce n'est rien. Ce n'est rien pour l'instant.",
        ("calm aside", "Ilya: Ça se ferme comment, un registre ? | Mara: À la main. De l'intérieur de la gaine."),
        "Bram: Les quartiers de l'équipage sont au-dessus. Il y a encore des affaires sur les lits. Je n'ai pas eu le cœur de ranger.",
        ("from=2", "Mara: Les registres se sont refermés. Je les avais graissés dans l'autre sens, pourtant."),
        ("from=2", "Theo: Encore la ventilation. Je propose qu'on arrête de respirer, ça simplifiera."),
    ],
    "Mission.Departure @Mission.KitchenFire": [
        "Theo: C'est ma cuisine. Il y a vingt couteaux au mur et une photo de ma grand-mère. Sauvez la photo.",
        "Theo: La vanne est basse, derrière le grand fourneau. Je me suis brûlé dessus tous les jours pendant six ans.",
        "Sofia: La fumée tue avant le feu. Baissé, et un tissu mouillé sur la bouche.",
        "Ilya: Un feu, ça éclaire. Pour une fois qu'on y verra quelque chose. Nous et le reste.",
        ("from=2", "Theo: Elle brûle encore ? Mais il reste quoi à brûler ?"),
        ("from=2", "Mara: Deuxième feu au même endroit. Les fourneaux sont froids depuis des jours."),
    ],
    "Mission.Departure @Mission.Smoke": [
        "Theo: Les gaines. Je ne pourrais pas. Rien que d'en parler, le plafond descend.",
        "Ilya: À plat ventre, une seule issue, aucun angle. J'ai connu mieux. On écoute avant chaque coude.",
        "Sofia: J'ai trois personnes qui toussent, dont moi. Prenez le temps qu'il faut. Mais pas plus.",
        ("calm", "Mara: Les filtres sont derrière une grille à quatre vis. Il en manquait déjà une."),
        ("from=2", "Mara: Encore de la suie. Le vaisseau a de mauvais poumons."),
        ("from=2", "Theo: Retour dans les gaines. J'ai mal au ventre pour vous."),
    ],
    "Mission.Departure @Mission.ColdStorage": [
        "Theo: Il y a quarante kilos de bœuf là-dedans. Je les connais presque par leur prénom.",
        "Theo: Refermez toujours la porte derrière vous. Réflexe de cuisinier. Et la poignée intérieure marche. Normalement.",
        "Sofia: Le froid engourdit les doigts avant qu'on s'en rende compte. Bougez-les.",
        "Ilya: Une seule porte, épaisse, et rien ne s'entend au travers. Dans les deux sens.",
        ("from=2", "Theo: Elle dégèle encore. J'ai l'impression de perdre un membre de la famille en plusieurs fois."),
        ("from=2", "Mara: Le compresseur a relâché. Il est vieux, il a peur. Parlez-lui, moi ça marche."),
    ],
    "Mission.Departure @Mission.Freezer": [
        "Ilya: La soute. Grand volume, plafond haut, caisses partout. On longe. On ne traverse pas.",
        "Theo: Le congélateur est au fond. Forcément. Personne ne range un congélateur près de la porte.",
        "Bram: Les bagages des passagers y sont encore. Tous étiquetés. J'y ai veillé.",
        "Nadia: J'ai chargé la Pétrel là-dedans cent fois. Le bruit résonne sur la gauche. Fiez-vous à la droite.",
        ("from=2", "Mara: Ce branchement n'aime pas la soute. Je le comprends."),
    ],
    "Mission.Departure @Mission.Hydroponics": [
        "Sofia: J'y allais pendant mes pauses. Ça sentait la terre. Dites-moi si ça sent encore la terre.",
        "Theo: Tomates, laitues, basilic. Si tout ça meurt, je cuisine des boîtes jusqu'à la fin. La fin de quoi, je préfère ne pas savoir.",
        "Ilya: Beaucoup de feuilles, beaucoup d'ombres. Si une plante bouge, ce n'est pas le vent.",
        "Mara: Trois vannes, un seul circuit. Il pousse plus fort que nous. Il faut être plus malin.",
        ("from=2", "Sofia: Les plantes tenaient bien, pourtant. Quelqu'un leur coupe l'eau, on dirait."),
        ("from=2", "Mara: Les pompes désamorcent encore. Même danse que la dernière fois : on repère, puis on court."),
    ],
    "Mission.Departure @Mission.Condensers": [
        "Mara: Les machines. J'y ai laissé un gant, une clé de douze et deux amis. Ne cherchez que la clé.",
        "Ilya: Personne n'est remonté des machines. Ça veut dire qu'il y a des armes par terre. On regarde où on marche.",
        "Theo: J'ai soif rien que d'y penser. Psychologique. Enfin, non. J'ai soif.",
        "Meridian: Je n'ai plus d'image de la salle des machines. J'ai encore du son. Je ne vous le recommande pas.",
        ("from=2", "Mara: Les condenseurs ont encore calé. Le sel, sûrement. J'espère que c'est du sel."),
    ],
    "Mission.Departure @Mission.CargoHull": [
        "Nadia: Si ça siffle, c'est petit. Si ça ne siffle plus, on ne reste pas pour regarder.",
        "Mara: Frappez franc. Dix coups forts valent mieux que trente petits. On n'aura pas droit aux trente.",
        "Ilya: Chaque coup de marteau est une invitation. On choisit sa cachette avant de frapper, pas après.",
        "Sofia: Si les oreilles bourdonnent, c'est la pression. Avalez votre salive, et éloignez-vous de la fissure.",
        ("from=2", "Nadia: Encore une brèche. La coque se fatigue. Moi aussi, notez."),
    ],
    "Mission.Departure @Mission.AuxEngine": [
        "Ilya: C'est le plus loin qu'on ait envoyé quelqu'un. On n'en parle pas. On écoute, c'est tout.",
        "Theo: Au retour, je vous fais un vrai repas. Chaud. Avec une nappe. J'ai trouvé une nappe.",
        "Sofia: J'ai préparé un lit à l'infirmerie. Au cas où. Je serai très contente de le défaire.",
        "Mara: Ce moteur, je l'ai démonté deux fois. Il a un sale caractère, mais il n'a jamais trahi personne.",
        "Bram: Tout le monde est réuni autour du poste. On n'a pas été aussi nombreux depuis le gala.",
        ("from=2", "Mara: Il a encore calé. Alors on y retourne, et on lui redemande poliment."),
    ],

    # ------------------------------------------------------------------------------------------
    # A step is done
    # ------------------------------------------------------------------------------------------
    "Mission.Objective": [
        "Mara: Reçu ici. Le voyant est passé au vert.",
        "Ilya: Un de moins. On ne s'attarde pas.",
        "Theo: Oh, le tableau a clignoté. En bien, je crois.",
        "Nadia: Bien joué. Prochaine balise.",
        "Bram: C'est du très beau travail. Vraiment.",
        "Sofia: Ça avance. Buvez une gorgée, si vous avez de quoi.",
        "Meridian: Intervention confirmée.",
        ("calm aside", "Theo: Ça veut dire que ça marche ? | Mara: Ça veut dire que ça ne fume pas. C'est déjà bien."),
        ("tense", "Ilya: Reçu. Ça s'est entendu de loin. On bouge."),
        ("tense", "Mara: C'est bon. Continuez, ne regardez pas derrière. Enfin, si. Regardez."),
        ("break", "Ilya: Reçu. Suivant."),
        ("break", "Theo: C'est fini ? Non ? Ah. Il en reste."),
        ("break", "Nadia: Oui, oui, parfait, la suite, vite, la suite."),
        ("to=crew", "Mara: Joli, {Listener}. Je n'aurais pas fait mieux. J'aurais juré davantage."),
        ("to=crew", "Theo: Bravo {Listener} ! Tu auras ma part de haricots. La moitié de ma part."),
    ],
    "Mission.Objective @Mission.Ventilation": [
        "Mara: Celui-là respire. J'entends la gaine d'ici.",
        "Theo: Ça sent quelque chose, tout à coup. Le vieux, le métal... et autre chose. Ne me dites pas quoi.",
        "Sofia: Un peu d'air. On ne se rendait pas compte.",
        "Ilya: Registre ouvert. Ce qui était coincé derrière peut circuler aussi. On garde ça en tête.",
        "Meridian: Débit partiel. Un volume se déplace dans la gaine. Ce n'est pas de l'air.",
    ],
    "Mission.Objective @Objective.KitchenFire.Gas": [
        "Theo: Le gaz est coupé ? Alors les têtes d'extinction : une aux fourneaux, une près de la réserve.",
        "Ilya: Gaz coupé. On garde le dos à un mur froid.",
    ],
    "Mission.Objective @Objective.KitchenFire.SprinklerA": [
        "Theo: Mes fourneaux sous l'eau. Tant pis. Ils en ont vu d'autres.",
        "Mara: Côté fourneaux, la pression tombe. Donc ça coule. Très bien.",
    ],
    "Mission.Objective @Objective.KitchenFire.SprinklerB": [
        "Theo: La réserve est arrosée. Le riz va gonfler. C'est le cadet de mes soucis, mais il va gonfler.",
        "Sofia: Attention à la vapeur, elle brûle autant que le feu.",
    ],
    "Mission.Objective @Mission.Smoke": [
        "Sofia: On respire déjà mieux. Merci. Vraiment.",
        "Theo: Un filtre changé. Et vous n'êtes toujours pas coincé là-dedans. Moi, je le serais. Je le suis, un peu.",
        "Mara: L'ancien, laissez-le sur place. S'il est lourd, ne regardez pas dedans.",
    ],
    "Mission.Objective @Objective.ColdStorage.Purge": [
        "Theo: On dirait un cochon qu'on égorge. Pardon. C'est le bruit que ça fait, une purge.",
        "Ilya: Tout le pont a entendu. On attend un peu, on écoute, puis le module.",
    ],
    "Mission.Objective @Objective.Hydroponics.ValveA": [
        "Mara: Celle du bassin tient. Aux autres, avant qu'elle lâche !",
        "Nadia: Une ! Continuez, ne ralentissez pas !",
    ],
    "Mission.Objective @Objective.Hydroponics.ValveB": [
        "Mara: Les rampes sont bloquées. Le circuit force, courez !",
        "Theo: Encore ! Encore ! Pardon, je crie. Encore !",
    ],
    "Mission.Objective @Objective.Hydroponics.ValveC": [
        "Mara: Le retour est fermé. Vite, les autres !",
        "Ilya: Vanne de retour, bien. On ne s'arrête pas.",
    ],
    "Mission.Objective @Mission.Condensers": [
        "Theo: J'entends des gouttes ! Des vraies ! C'est la plus belle chose que j'aie entendue cette semaine.",
        "Mara: Un condenseur, ça ronronne. S'il claque, on recule.",
        "Bram: De l'eau. Je ressors les verres. Les propres. Il en reste deux.",
    ],
    "Mission.Objective @Mission.CargoHull": [
        "Nadia: Plaque posée. La pression ne bouge plus de ce côté. Belle soudure.",
        "Ilya: Maintenant, silence. On se cache, on compte jusqu'à cent, on écoute.",
        "Sofia: On a entendu les coups par la radio. Et autre chose, entre les coups.",
    ],
    "Mission.Objective @Objective.Engine.Isolate": [
        "Ilya: Moteur isolé. On n'est plus que sur les réserves. Pas de gestes inutiles.",
        "Theo: Isolé, comme nous. Pardon. Je me tais.",
    ],
    "Mission.Objective @Objective.Engine.InjectorA": [
        "Mara: Celui du haut est neuf. L'ancien était rongé ? Rongé comment ?",
        "Nadia: Un injecteur. Le moteur reprend des couleurs.",
    ],
    "Mission.Objective @Objective.Engine.InjectorB": [
        "Mara: L'injecteur du bas aussi. Il a envie de repartir, je le sens dans le plancher.",
        "Theo: J'ai mis l'eau à chauffer. Par superstition.",
    ],
    "Mission.Objective @Objective.Engine.StarterA": [
        "Mara: Bâbord armé ! L'autre, vite, il ne tiendra pas !",
    ],
    "Mission.Objective @Objective.Engine.StarterB": [
        "Mara: Tribord armé ! L'autre côté, courez !",
    ],

    # ------------------------------------------------------------------------------------------
    # It takes too long. Never a number: the ship does not count for us.
    # ------------------------------------------------------------------------------------------
    "Mission.Pressure": [
        "Sofia: Je ne veux pas presser qui que ce soit. Mais ça se dégrade.",
        "Ilya: La situation change. On abrège.",
        "Theo: Le tableau vient d'allumer un voyant que je ne connaissais pas. Mara non plus ne le connaissait pas.",
        "Nadia: On perd de l'altitude, façon de parler. Il faut conclure.",
        "Bram: Je ne voudrais pas paraître insistant. Je le suis un peu.",
        "Mara: Ça grince dans les cloisons. Elle s'impatiente.",
        ("aside", "Theo: Ça va aller ? | Ilya: Demande-moi plus tard."),
        ("break", "Ilya: Plus vite."),
        ("break", "Sofia: J'ai compté les pansements. Je les recompte. Dépêchez-vous, s'il vous plaît."),
        ("break", "Theo: On va mourir ici, hein ? Non, ne répondez pas. Marchez."),
        ("break", "Mara: Je l'entends qui se tord. Tout le vaisseau se tord. Finissez !"),
        ("break", "Bram: Les passagers sont priés de garder leur calme. Je suis prié de garder mon calme."),
    ],
    "Mission.Pressure @Mission.SubstationB": [
        "Mara: Quand la B s'arrête, tout ce qui dort au chaud contre ses gaines se réveille. Pressons.",
        "Ilya: Mouvement sur le trajet du retour. On finit, et on écoute avant chaque porte.",
        "Theo: Les lampes baissent aussi chez nous. C'est normal, que ça baisse chez nous ?",
    ],
    "Mission.Pressure @Mission.Ventilation": [
        "Sofia: J'ai couché tout le monde par terre. L'air est meilleur en bas. Un peu.",
        "Theo: Je bâille sans arrêt. Sofia dit que ce n'est pas la fatigue.",
        "Meridian: Je réduis l'éclairage de la salle de commandes. La combustion n'est pas en cause. C'est pour vous inciter au calme.",
    ],
    "Mission.Pressure @Mission.KitchenFire": [
        "Theo: J'entends mes casseroles tomber. Une par une. Je reconnais le bruit de chacune.",
        "Mara: La cloison chauffe. Quand la peinture cloque, on ne reste pas devant.",
        "Sofia: On voit la fumée sous la porte. J'ai mis des serviettes mouillées.",
    ],
    "Mission.Pressure @Mission.Smoke": [
        "Sofia: Un de nos blessés vient de cracher noir. Il nous faut ces filtres.",
        "Theo: Je respire dans une passoire et un torchon. Ça marche mal, mais ça sent le thym.",
    ],
    "Mission.Pressure @Mission.ColdStorage": [
        "Theo: Ça goutte sous la porte. C'est rose. C'est très mauvais signe, rose.",
        "Ilya: Une odeur de viande, ça attire. Pas que Théo.",
    ],
    "Mission.Pressure @Mission.Freezer": [
        "Theo: Je retourne les morceaux toutes les dix minutes, comme des malades. Ça ne les soigne pas.",
        "Sofia: Si ça tourne, on ne le mange pas. Même si on a faim. Surtout si on a faim.",
    ],
    "Mission.Pressure @Mission.Hydroponics": [
        "Sofia: Les feuilles se couchent sur la caméra. On dirait qu'elles dorment.",
        "Mara: Les pompes tournent à sec. Elles vont se mordre la queue et casser.",
    ],
    "Mission.Pressure @Mission.Condensers": [
        "Theo: Il reste un fond de bouilloire. On se le regarde tous poliment.",
        "Sofia: Un mal de tête, c'est la soif. Ici, tout le monde a mal à la tête.",
    ],
    "Mission.Pressure @Mission.CargoHull": [
        "Nadia: Mes oreilles ont claqué. Jusqu'ici. Donc ça s'ouvre, là-bas.",
        "Mara: La coque chante. Quand elle s'arrête de chanter, c'est qu'elle a cédé.",
    ],
    "Mission.Pressure @Mission.AuxEngine": [
        "Theo: On a éteint tout ce qu'on pouvait. On se parle dans le noir. C'est presque intime.",
        "Ilya: Réserves basses. La porte de la salle est électrique. Voilà. Vous savez ce que je sais.",
        "Bram: Les ponts passagers s'éteignent. J'ai entendu quelqu'un frapper contre une cloison. Et puis plus.",
        "Meridian: J'ai mis en veille une partie de moi-même. Je ne sais plus laquelle.",
    ],

    # ------------------------------------------------------------------------------------------
    # Done: now the way back
    # ------------------------------------------------------------------------------------------
    "Mission.Returning": [
        "Ilya: Le retour, c'est là qu'on perd les gens. On ne relâche rien.",
        "Theo: Je mets la table ! Enfin, je pousse les papiers.",
        "Sofia: C'est fait. Maintenant, doucement. Il n'y a plus de raison de courir.",
        "Nadia: Demi-tour, cap sur la maison. Ne sautez pas les vérifications.",
        "Bram: Nous vous gardons la porte. Et une couverture.",
        "Mara: Ça ronronne. Rentrez par où c'est éclairé.",
        ("calm aside", "Theo: Donc c'est réparé ? | Mara: Pour aujourd'hui. | Theo: J'aime bien, aujourd'hui."),
        ("tense", "Ilya: Travail fini. Le bruit a porté. On ne reprend pas le même couloir si on peut l'éviter."),
        ("tense", "Sofia: Ne vous arrêtez plus. On vous soigne ici, pas là-bas."),
        ("break", "Ilya: Rentrez. C'est tout."),
        ("break", "Theo: C'est bon, c'est bon, c'est bon. La porte est ouverte. Vite, la porte est ouverte."),
        ("break", "Nadia: Revenez. Vous m'entendez toujours ? Dites quelque chose, soufflez dans le micro."),
        ("to=crew", "Mara: C'est du solide, {Listener}. Rentre avant de vouloir l'améliorer."),
        ("to=crew", "Ilya: Bon travail, {Listener}. Même chemin à l'envers, deux fois plus lentement."),
    ],
    "Mission.Returning @Mission.SubstationB": [
        "Theo: La lumière du couloir est revenue ! J'avais oublié la couleur des murs. C'est moche. C'est magnifique.",
        "Ilya: Courant rétabli. Ce qui aimait le noir va chercher un autre coin. Ne soyez pas dedans.",
    ],
    "Mission.Returning @Mission.Ventilation": [
        "Sofia: Tout le monde a relevé la tête en même temps. On respire.",
        "Theo: Oh, de l'air ! Il sent la chaussette, mais c'est de l'air.",
    ],
    "Mission.Returning @Mission.KitchenFire": [
        "Theo: Éteinte ? Et la photo ? Non, ne revenez pas pour la photo. Il y a une chance qu'elle y soit encore ?",
        "Sofia: Lavez-vous le visage dès que possible. La suie, ça ronge.",
    ],
    "Mission.Returning @Mission.Smoke": [
        "Sofia: Plus personne ne tousse. J'écoute dormir les gens. C'est un beau bruit.",
        "Theo: Sortez de ce tuyau, je vous en supplie. J'étouffe par procuration.",
    ],
    "Mission.Returning @Mission.ColdStorage": [
        "Theo: Il repart ! Je l'entends givrer ! Bon, non, je ne l'entends pas. Mais j'imagine très bien.",
        "Mara: Compresseur stable. Dites-lui merci en sortant. Ça ne coûte rien.",
    ],
    "Mission.Returning @Mission.Freezer": [
        "Nadia: Pour sortir de la soute, gardez la paroi à main gauche. Le noir du milieu ne sert à rien.",
        "Theo: Il tourne ! Un seul, tout seul au fond de la soute. Brave petit.",
    ],
    "Mission.Returning @Mission.Hydroponics": [
        "Sofia: L'eau remonte. J'ai vu une feuille bouger sur l'image. Une feuille, cette fois.",
        "Ilya: Trois vannes, trois fois du bruit. On sort sans couper par les bacs.",
    ],
    "Mission.Returning @Mission.Condensers": [
        "Bram: La fontaine du pont a hoqueté. Nous l'avons applaudie.",
        "Mara: Si vous voyez ma clé de douze... Non. Rentrez.",
    ],
    "Mission.Returning @Mission.CargoHull": [
        "Nadia: Pression stable. Une coque qui tient, c'est le seul poème que je connaisse.",
        "Ilya: Marteau rangé, pas feutrés. Ils cherchent encore d'où venait le bruit.",
    ],
    "Mission.Returning @Mission.AuxEngine": [
        "Mara: Il tourne. Écoutez-le. Écoutez-le ! Vieille carne. Je savais bien.",
        "Theo: La nappe est mise. Il y a même une bougie. Sofia a dit pas de bougie. Il y a une bougie.",
        "Ilya: C'est le plus long retour du vaisseau. On le fait pièce par pièce. On est là tout du long.",
    ],

    # ------------------------------------------------------------------------------------------
    # Back in the control room
    # ------------------------------------------------------------------------------------------
    "Mission.Succeeded": [
        "Ilya: Porte verrouillée. Tout le monde est là. Bien.",
        "Theo: Asseyez-vous. Non, pas là, c'est mon garde-manger.",
        "Sofia: Montrez-moi vos mains. Les deux. Voilà. Rien de cassé.",
        "Bram: Bon retour parmi nous. Puis-je prendre votre manteau ? C'est idiot. Ça me fait du bien de le demander.",
        "Nadia: Atterrissage propre. J'ai vu pire. J'ai fait pire.",
        "Mara: Bon. Une panne de moins. Laissez-moi deux minutes avant la suivante.",
        ("calm aside", "Theo: On fête ça ? | Ilya: Avec quoi ? | Theo: Avec retenue."),
        ("tense", "Sofia: Vous tremblez. C'est normal, ça part. Ça met plus longtemps à chaque fois, mais ça part."),
        ("break", "Ilya: Vous êtes là. Bon. Je vais dormir debout."),
        ("break", "Theo: Je n'y croyais plus. Je suis désolé. Je n'y croyais plus du tout."),
        ("break", "Nadia: Ne repartez pas tout de suite. Restez dans la pièce. Juste un peu."),
        ("to=officer", "Mara: Vous avez encore de la graisse sur la joue. Ça vous va bien."),
        ("to=crew", "Theo: {Listener} ! Entier ? Tout y est ? Je recompte quand même."),
        ("to=crew", "Mara: Tu l'as fait, {Listener}. Ne prends pas l'habitude, je tiens à ma place."),
    ],
    "Mission.Succeeded @Mission.SubstationB": [
        ("once aside", "Mara: Ce relais. On ne l'a pas forcé, on l'a retiré. | Ilya: On en reparlera. Porte fermée."),
        "Theo: On a de nouveau du courant en bas. J'ai rallumé le frigo du bureau. Il y avait un yaourt.",
    ],
    "Mission.Succeeded @Mission.Ventilation": [
        ("aside", "Bram: Fermés de l'intérieur, dit l'ordinateur. L'intérieur de quoi ? | Mara: De la gaine, Bram. | Bram: J'espérais une autre réponse."),
        "Sofia: J'ai repris le pouls de tout le monde. On est vivants, c'est officiel.",
    ],
    "Mission.Succeeded @Mission.KitchenFire": [
        "Theo: Elle sent la fumée, votre veste. Elle sent ma cuisine. Laissez-la là un moment.",
        ("aside", "Theo: Je faisais mijoter un bouillon, quand tout a commencé. | Sofia: Ce n'est pas ton bouillon, Théo. | Theo: Non. Il était éteint."),
    ],
    "Mission.Succeeded @Mission.Smoke": [
        ("aside", "Theo: Des cheveux dans les filtres. | Sofia: Longs ou courts ? | Theo: Pourquoi tu demandes ça ?"),
        "Ilya: Personne ne rampe mieux que vous. Je ne sais pas si c'est un compliment.",
    ],
    "Mission.Succeeded @Mission.ColdStorage": [
        "Theo: Quarante kilos de bœuf vous doivent la vie. Façon de parler.",
        "Bram: Monsieur Marchal a pleuré devant un compresseur. Nous n'en parlerons plus.",
    ],
    "Mission.Succeeded @Mission.Freezer": [
        "Theo: On a sauvé ce qu'on a pu. J'ai fait une liste. Il y a aussi une liste de ce qu'on n'a pas pu. Elle est plus longue.",
        "Nadia: La soute, aller et retour. Je vous engage comme copilote.",
    ],
    "Mission.Succeeded @Mission.Hydroponics": [
        "Sofia: Vous sentez la terre. Ne vous changez pas tout de suite.",
        "Theo: Je peux refaire une salade. Une vraie. Je vais pleurer dans la vinaigrette.",
    ],
    "Mission.Succeeded @Mission.Condensers": [
        "Theo: Elle a un goût de vis. J'en reprends un verre.",
        "Ilya: Vous êtes descendu aux machines et vous en êtes remonté. Vous êtes le premier. Gardez-le pour vous, ça porte malheur.",
    ],
    "Mission.Succeeded @Mission.CargoHull": [
        "Nadia: J'ai regardé vos soudures à la caméra. C'est affreux. C'est parfait.",
        "Ilya: Ils ont tourné longtemps autour des plaques. Et ils sont partis. Pour l'instant, la soute est à nous.",
    ],
    "Mission.Succeeded @Mission.AuxEngine": [
        "Theo: Servez-vous. C'est chaud. C'est un ordre du cuisinier.",
        "Sofia: J'ai défait le lit. J'avais promis.",
        "Bram: Les ponts passagers se rallument un par un. Si quelqu'un m'attend quelque part, il verra au moins la porte.",
        "Ilya: Je n'aurais pas parié. J'ai parié quand même. Théo me doit une ration.",
    ],

    # ------------------------------------------------------------------------------------------
    # Lost
    # ------------------------------------------------------------------------------------------
    "Mission.Failed": [
        "Mara: On l'a perdu. C'est la machine qui a lâché, pas vous.",
        "Ilya: On laisse. On rentre. On tiendra autrement.",
        "Sofia: Ce n'est pas grave. Si, c'est grave. Mais vous êtes en vie, et ça, je peux travailler avec.",
        "Theo: Bon. On fera sans. On devient très bons pour faire sans.",
        "Nadia: Remise de gaz. On ne pose pas un appareil sur une piste en feu.",
        "Bram: Au nom de l'équipage, merci d'avoir essayé. Je le pense.",
        ("break", "Ilya: C'est fini. Rentrez."),
        ("break", "Theo: Je le savais. Je le savais depuis le début. Je ne voulais pas le dire."),
        ("break", "Mara: Elle nous lâche morceau par morceau."),
        ("break", "Sofia: Garrot, heure de pose, surveiller les extrémités. Pardon. On vous attend."),
        ("to=crew", "Mara: Laisse tomber, {Listener}. Un pont, ça se perd. Pas toi."),
    ],
    "Campaign.Lost": [
        ("aside", "Theo: On aurait pu y aller. | Ilya: On aurait pu mourir aussi. | Theo: Oui, mais on aurait pu y aller."),
        ("aside", "Mara: J'entends ce qu'on n'a pas réparé. La nuit, surtout. | Sofia: Il n'y a plus de nuit, Mara. | Mara: Justement."),
        "Ilya: On a choisi. On assume. Le prochain problème sera plus loin.",
        "Sofia: J'ai rayé l'endroit sur le plan. Je déteste rayer des endroits.",
        "Bram: Encore un pont que je ne ferai plus visiter.",
        ("break", "Theo: Le vaisseau rétrécit. Vous ne trouvez pas qu'il rétrécit ?"),
        ("break", "Mara: Une pièce après l'autre. Elle nous pousse vers une seule pièce."),
    ],
    "Campaign.Lost @Mission.Ventilation": [
        "Ilya: Pont technique abandonné. Ce qui y monte n'a plus de raison d'en redescendre.",
        "Theo: On entend marcher en dessous. Personne n'est en dessous. J'ai compté.",
    ],
    "Campaign.Lost @Mission.KitchenFire": [
        "Theo: Six ans. Six ans de service. Il y avait la marque de mon coude sur le plan de travail.",
        "Theo: Je ne veux pas de condoléances pour une cuisine. Bon. Un peu.",
    ],
    "Campaign.Lost @Mission.Smoke": [
        "Sofia: J'ai jeté la moitié de la pharmacie. J'ai lu chaque étiquette avant. Il faudra être plus prudents. S'il vous plaît.",
    ],
    "Campaign.Lost @Mission.ColdStorage": [
        "Theo: J'ai refermé la chambre froide. J'ai mis un mot sur la porte. « Ne pas ouvrir. » C'est moi que je préviens.",
    ],
    "Campaign.Lost @Mission.Freezer": [
        "Theo: Boîtes à midi, boîtes le soir. Je vais inventer des noms, vous verrez, on n'y pensera plus.",
    ],
    "Campaign.Lost @Mission.Hydroponics": [
        "Sofia: J'avais gardé un pied de basilic dans un gobelet. Il est sur mon bureau. C'est tout ce qu'il reste des serres.",
        "Theo: Plus une feuille verte à bord. Même les moisissures sont grises.",
    ],
    "Campaign.Lost @Mission.Condensers": [
        "Theo: On compte l'eau à la gorgée. J'ai repris un verre gradué de la cuisine. Personne ne me parle plus.",
    ],
    "Campaign.Lost @Mission.CargoHull": [
        "Nadia: La soute est ouverte sur le vide. Tous ces bagages dehors, bien étiquetés, autour de Saturne.",
        "Bram: Quatre cents valises. J'avais promis qu'elles suivraient.",
    ],
    "Campaign.Lost @Mission.AuxEngine": [
        "Mara: Le moteur ne répond plus. Je continue de lui parler. On ne sait jamais.",
        "Ilya: Moins de courant, plus d'ombre. On adapte les rondes.",
    ],
    "Campaign.Relapsed": [
        "Mara: Le bricolage a lâché. Ce n'est pas une faute, c'est du ruban adhésif.",
        "Theo: Ce qu'on avait rafistolé s'est dérafistolé.",
        "Ilya: On savait que ça ne tiendrait pas. Cette fois, on y va avec les pièces.",
        "Nadia: Réparation de fortune, fortune terminée.",
        ("break", "Mara: Encore. Tout ce que je touche se redéfait."),
        ("break", "Ilya: On y retourne. Évidemment."),
    ],

    # ------------------------------------------------------------------------------------------
    # At work
    # ------------------------------------------------------------------------------------------
    "Repair.Makeshift": [
        "Mara: Ça tiendra un moment. Pas longtemps. Si vous trouvez les bonnes pièces, on y retourne.",
        "Mara: Du ruban et de la foi. J'ai vu des moteurs vivre dix ans avec ça. J'en ai vu d'autres.",
        "Nadia: C'est ce qu'on appelle une réparation de piste. Ça sert à rentrer, pas à repartir.",
        "Theo: C'est réparé ou c'est décoré ?",
        "Ilya: Provisoire. Noté. On prévoit d'y revenir.",
        "Meridian: Réparation non conforme. Je l'enregistre comme un sursis.",
        ("break", "Mara: Ça ne tiendra pas. Rien ne tient. Mais merci."),
    ],
    "Repair.Slipped": [
        "Mara: Elle a lâché ! Refaites la première, vite !",
        "Theo: Ça s'est rouvert ! Enfin, je crois ! Le tableau dit que ça s'est rouvert !",
        "Nadia: Raté pour cette fois. On reprend au début, plus serré entre les deux.",
        "Mara: Perdu la pression. Soufflez, repérez le chemin, et recommencez d'un seul élan.",
        "Ilya: Trop lent. Ce n'est rien. On recommence.",
    ],
}
