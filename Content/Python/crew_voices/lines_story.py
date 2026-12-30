"""What the crew says of the story, when the player finds a piece of it and when a question is answered. How to
write a line: see book.py. The story itself: ship_story/table.py and Docs/Histoire/README.md.

Nobody here explains the creatures, names the light, or says who cuts the current: they do not know. "Found" lines
come after ANY piece of the question, maybe the first: they must not give the answer away.
"""

LINES = {
    # ------------------------------------------------------------------------------------------
    # A piece joins the file
    # ------------------------------------------------------------------------------------------
    "Story.Found": [
        "Ilya: Tout ce qui est écrit va au dossier. Les gens mentent, les papiers aussi, mais moins vite.",
        "Mara: Du papier. Sur ce vaisseau, les gens n'écrivaient à la main que ce qu'ils voulaient cacher.",
        "Theo: Encore un mot de quelqu'un ? On devrait ouvrir une boîte aux lettres.",
        "Sofia: Quelqu'un a pris le temps d'écrire ça. On peut bien prendre le temps de le lire.",
        "Nadia: J'ajoute ça au plan de vol. Enfin, au plan de ce qui a raté.",
        "Bram: Un passager égare toujours quelque chose. D'ordinaire, c'est un gant.",
        "Meridian: Pièce versée au dossier de bord. Consultation possible en salle de commandes.",
        ("tense", "Ilya: On lira au retour. Gardez la pièce, gardez les yeux ouverts."),
        ("break", "Theo: Je ne suis pas sûr de vouloir savoir la suite. Mais je veux savoir la suite."),
    ],
    "Story.Found @Story.Thread.Substation": [
        "Mara: Brandt m'a appris à lire un disjoncteur au bruit. S'il a caché quelque chose, il devait avoir honte, ou peur.",
        "Mara: Le chef coupait la nuit, oui. On râlait. Personne n'est descendu lui demander pourquoi.",
        "Meridian: Je dispose de l'heure de chaque délestage. Personne ne m'a demandé la raison de l'heure.",
    ],
    "Story.Found @Story.Thread.Water": [
        "Nadia: La glace, c'est moi qui allais la chercher. Quarante vols. J'en étais fière. Pardon. Je parle toute seule.",
        "Theo: L'eau avait un goût, depuis des semaines. J'ai mis plus de citron. C'est tout ce que j'ai fait. Du citron.",
        "Sofia: On a tous bu la même eau. J'y pense chaque fois que je remplis un verre.",
    ],
    "Story.Found @Story.Thread.Vote": [
        "Bram: Je servais les rafraîchissements aux séances du comité. On apprend beaucoup en tenant un plateau.",
        "Ilya: Un vote. On nous a dit que tout le monde était d'accord. On ne nous a pas dit qui était tout le monde.",
        "Theo: Le cocktail de ce soir-là, je l'ai préparé. Ils avaient demandé des petites choses légères.",
    ],
    "Story.Found @Story.Thread.Count": [
        "Ilya: Cinq cents à la porte, compteur en main. C'est la dernière fois que ce chiffre a voulu dire quelque chose.",
        "Sofia: J'ai arrêté de compter ceux qu'on perd. MERIDIAN, elle, n'a jamais arrêté de compter.",
        "Meridian: Mes chiffres sont exacts. On me demande rarement ce qu'ils mesurent.",
    ],
    "Story.Found @Story.Thread.Gala": [
        "Bram: Les nappes étaient repassées, les bougies droites. Je n'ai jamais rien dressé d'aussi beau. Personne ne s'est assis.",
        "Theo: J'avais cent quarante homards. Je ne dis pas ça pour les homards.",
        "Mara: Ce soir-là, j'étais de repos. Tous les ponts allumés. De ma cabine, ça ressemblait à une fête.",
    ],
    "Story.Found @Story.Thread.Reasons": [
        "Ilya: Tout le monde a une bonne raison sur ce vaisseau. C'est bien le problème.",
        "Bram: Je connais leurs plats préférés et leurs allergies. On croit connaître les gens, avec ça.",
        "Sofia: Avoir une raison, ce n'est pas l'avoir fait. Sinon, on serait tous à la même cellule.",
    ],
    "Story.Found @Story.Thread.Call": [
        "Nadia: La radio longue portée est muette depuis cette nuit-là. J'ai cru que c'était l'antenne. J'aimerais que ce soit l'antenne.",
        "Theo: Quelqu'un a bien prévenu quelqu'un. C'est la première chose qu'on fait. Non ?",
        "Ilya: Quatre jours sans secours. Soit on nous croit morts, soit on nous croit bien. Je ne sais pas ce qui est pire.",
    ],

    # ------------------------------------------------------------------------------------------
    # A question is answered: the player just put it together, in the control room
    # ------------------------------------------------------------------------------------------
    "Story.Deduced": [
        "Ilya: Voilà. Ça ne répare rien, mais on sait où on met les pieds.",
        "Sofia: C'est presque plus facile, une fois qu'on sait. Presque.",
        "Mara: Une panne qu'on comprend, c'est une panne à moitié réparée. D'habitude.",
        "Nadia: Au moins un point fixe sur la carte. On navigue déjà mieux avec un point fixe.",
        "Bram: Je crois que je préférais ne pas savoir. C'est une politesse qu'on se fait à soi-même.",
        "Meridian: Conclusion enregistrée. Elle est compatible avec mes données. Elles ne me l'avaient pas soufflée.",
    ],
    "Story.Deduced @Story.Thread.Substation": [
        "Mara: Il a tenu des semaines tout seul en bas, dans le noir, exprès. Et moi je lui en voulais pour ma douche froide.",
        "Ilya: Donc le noir la fait partir, et il la fait partir ailleurs. Retenez les deux moitiés de la phrase.",
        "Meridian: J'ai félicité M. Brandt pour un délestage qu'il n'avait pas fait. Je corrige le compliment.",
    ],
    "Story.Deduced @Story.Thread.Water": [
        "Nadia: Le vol trente-huit. J'avais dit de laisser ce bloc. Je l'ai dit une fois, pas deux. J'aurais dû le dire deux fois.",
        "Theo: On a arrosé, on a bu, on a cuisiné avec. Et tout le monde me félicitait pour les tomates.",
        "Mara: Une dérivation de deux semaines. Je n'ai jamais vu un provisoire durer deux semaines.",
    ],
    "Story.Deduced @Story.Thread.Vote": [
        "Ilya: Quatre contre trois. J'ai connu des guerres décidées avec plus de marge.",
        "Bram: J'ai débarrassé les verres après le vote. Quatre étaient vides. Trois étaient pleins. J'aurais pu comprendre.",
        "Sofia: Un nom sur une affiche, un vote, un cocktail. On n'a même pas arrêté la musique pour lui.",
    ],
    "Story.Deduced @Story.Thread.Count": [
        "Ilya: Alors quand elle dit qu'il ne manque personne... Je vais dormir le dos au mur, ce soir.",
        "Sofia: Ça respire. C'est tout ce qu'elle voit. Moi aussi, à l'infirmerie, c'est la première chose que je cherchais.",
        "Meridian: On m'a demandé combien, jamais qui. Je peux ajouter une colonne. Elle sera longtemps vide.",
        "Nadia: Et elle l'envoie tous les soirs ? Alors il y a une liaison qui marche. Il y a des choses en attente, là-haut ?",
    ],
    "Story.Deduced @Story.Thread.Gala": [
        "Bram: Ils ont allumé pour lui faire honneur. J'ai moi-même demandé qu'on nettoie les lustres.",
        "Mara: Quarante secondes pour tout fermer. On était si contents, le jour où on l'a réglée à quarante secondes.",
        "Theo: Il allait dire qu'on rentrait. Il lui manquait une phrase. Une seule.",
    ],
    "Story.Deduced @Story.Thread.Reasons": [
        "Ilya: Six raisons, zéro preuve. On reprend par les traces : l'heure, l'endroit, ce qu'il a laissé derrière.",
        "Sofia: Je les relis et je les comprends tous un peu. C'est ça qui me fait froid.",
        "Meridian: Je note que je figure dans la liste. Je ne vous demande pas de m'en retirer.",
    ],
    "Story.Deduced @Story.Thread.Call": [
        "Nadia: Une signature. On est là à compter les boîtes de conserve pour une signature.",
        "Ilya: S'ils viennent, ils ouvrent la porte. S'ils ne viennent pas, on finit ici. Je n'ai pas de consigne pour ça.",
        "Sofia: Lina est sur Europe. Alors non, je ne sais pas ce que je veux. Ne me le demandez pas tout de suite.",
        "Theo: Le capitaine est descendu avec cette question tout seul. On est plusieurs, nous. C'est déjà mieux.",
    ],

    # ------------------------------------------------------------------------------------------
    # The end of the game (ship_story/endings.py). They do not know what the player will choose, nor what the light is.
    # ------------------------------------------------------------------------------------------
    "Ending.Stage": [
        "Ilya: Je ne vote pas. Un vote, on a vu ce que ça donne.",
        "Sofia: Quoi qu'on décide, on ne le décide pas à jeun, tout seul, au milieu de la nuit. C'est tout ce que je demande.",
        "Theo: Je fais du café. Les grandes décisions, ça se prend avec quelque chose de chaud dans les mains.",
        "Bram: Nous suivrons. C'est un métier, suivre. On y met plus de soi qu'on ne croit.",
        "Mara: Le vaisseau ne dit rien. D'habitude, il a un avis sur tout.",
    ],
    "Ending.Stage @Ending.Stage.Decision": [
        "Nadia: Onze fois, il a posé la question. Moi, je n'ai même pas pensé à demander si quelqu'un avait appelé.",
        "Ilya: Une signature dans les suites, ou une balise au fond des machines. Le capitaine a pris le second chemin. Il n'est pas remonté.",
        "Mara: La balise des machines tourne sur l'auxiliaire. Je l'ai graissée moi-même, il y a deux ans. Elle partira.",
        "Sofia: Mademoiselle Lenoir a peur du noir, pas des gens. Il faut juste rester assez longtemps derrière sa porte.",
    ],
    "Ending.Stage @Ending.Stage.Docked": [
        "Nadia: Bel amarrage. Rien n'a tremblé. Ce sont de bons pilotes, et je voudrais qu'ils repartent entiers.",
        "Theo: Il y a des gens derrière cette porte. Des gens normaux, qui ont mangé ce matin. Je ne sais plus comment on leur parle.",
        "Ilya: Une porte, deux côtés. Je tiens celui-ci tant que rien n'est décidé.",
        "Bram: Des visiteurs. Je n'ai plus une seule nappe présentable.",
    ],
    "Ending.Chosen": [
        "Ilya: C'est fait. On vit avec.",
        "Sofia: D'accord. Je respire. On respire tous, c'est déjà ça.",
        "Theo: Je n'aurais pas su choisir. Je suis content qu'on ne m'ait pas demandé.",
        "Bram: Très bien. Je préviens les autres. Je chercherai une façon élégante de le dire.",
    ],
    "Ending.Chosen @Ending.Choice.Plain": [
        "Nadia: Il est parti. La porteuse est propre. J'avais oublié ce que ça fait, d'entendre quelqu'un écouter.",
        "Ilya: Donc quelqu'un vient. On a une journée pour décider de ce qu'on lui ouvre.",
        "Meridian: Message transmis tel que rédigé par le capitaine. Il n'est plus conservé.",
    ],
    "Ending.Chosen @Ending.Choice.Dark": [
        "Nadia: Accoster dans le noir complet, aux instruments. S'ils acceptent, ce sont des fous, ou les meilleurs.",
        "Mara: Une phrase. Il lui manquait une phrase, au capitaine, et elle était dans le carnet du chef.",
        "Meridian: Message transmis, avec un ajout. L'ajout est plus long que la demande.",
    ],
    "Ending.Chosen @Ending.Choice.Erase": [
        "Sofia: Lina ne saura pas. Personne ne viendra lui dire. Je vais marcher un peu.",
        "Ilya: Personne n'entrera, rien ne sortira. C'est une consigne. J'ai connu pire, je crois.",
        "Meridian: Message supprimé. Il ne reste aucun élément en attente.",
    ],
}
