# Secourir l'équipage et gérer son moral

Ce qui a été ajouté, pourquoi, et comment le mettre en place. Le code n'est **pas encore compilé**.

## 1. L'interphone (plugin `Intercom`, réutilisable)

- Des **postes d'interphone** dans les salles. Chacun porte un nom (« Chambre froide, pont 2 »).
- Une **console** dans la salle de commandes : elle sonne et affiche **d'où vient l'appel**, c'est-à-dire le poste et jamais la personne. On répond, on pose des questions, on raccroche, avec des boutons physiques.
- Un appel sans réponse resonne plus tard, trois fois par défaut, puis il est **manqué**.
- Trois questions : « Tu es où ? », « Qui est avec toi ? », « Prouve-moi que c'est toi ». Les réponses sont des données : un profil d'appelant par personne.
- L'interphone **retient les voix entendues**. Ce souvenir est sauvegardé, et c'est la matière première de la Mimique.

## 2. Les équipiers perdus appellent (pont `CrewRescueIntercomBridge`)

- Un équipier perdu, par exemple Nadia enfermée dans une salle, appelle la salle de commandes depuis le poste le plus proche de lui. Sa première phrase est son appel au secours.
- Si on lui a parlé, il attend quatre minutes avant de rappeler.
- **Un vrai appel ignoré coûte cher** : chaque appel manqué compte. Au-delà de `Max Unanswered Calls`, réglé sur l'équipier, il est **emporté**. Il disparaît pour ce run, l'événement `Event.Crew.Taken` part, et le moral de l'équipage baisse. Par défaut le réglage vaut 0 (jamais emporté) : à régler sur chaque équipier, je propose 3.

## 3. La Mimique (pont `CreatureIntercomBridge`)

Le comportement **Fake Intercom Call** est ajouté à l'archétype Mimique par `creature_setup.py`. Quand le joueur est loin et ne la voit pas, la Mimique appelle depuis le poste le plus proche **avec une voix que le joueur a déjà entendue**. Elle attend ensuite cachée près de ce poste tant que ça sonne, puis deux minutes de plus si on a décroché.

**Comment la démasquer.** Elle ne sait dire que ce qu'elle a entendu :
- **Elle répond à côté.** À chaque question, elle rejoue une phrase déjà dite par la vraie personne. Si on repose la même question, elle ne répond pas forcément la même chose.
- **Le lieu ne colle pas.** La console affiche « Bar, pont 3 », et la voix dit « je suis coincée dans la chambre froide », parce qu'elle rejoue l'ancien appel. Autre cas : la voix est celle de quelqu'un que le Dispatch sait en mission ailleurs, ou déjà rentré.
- **La preuve personnelle.** « Prouve-moi que c'est toi » : la vraie Nadia répond « La Pétrel ! », le nom de sa navette. On l'apprend en partageant un repas avec Mara (voir plus bas). La Mimique, elle, rejoue une phrase au hasard.
- **Le son.** Sous un vrai appel on entend un fond (souffle, bruit de salle). Sous la Mimique il n'y a rien entre les mots, sa voix est un peu plus grave et elle a un léger écho métallique. Ces trois réglages sont dans *Project Settings > Intercom*, sons à fournir.
- **Jamais systématique.** Au plus un appel sur trois vient de la Mimique, avec au moins 5 minutes entre deux, et seulement après un premier vrai appel décroché.

## 4. Le moral (Dispatch)

Je n'ai pas créé de deuxième jauge : le **stress du Dispatch** est le moral.
- **Panique** : à partir de 0,7 de stress, un équipier peut paniquer à la radio en arrivant sur zone ou en repartant. La réussite de la mission baisse et le reste de l'équipe stresse.
- **Fuite** : à partir de 0,92, en arrivant, il peut s'enfuir et se cacher dans la zone. Il passe alors « disparu » et on peut le retrouver.
- **Refus** : il existait déjà, au-dessus de 0,65 (0,85 avant l'équilibrage, voir Docs/Equilibrage).
- **Repos** : « laisser dormir » quelqu'un. Il est indisponible quelques heures, et son stress et sa fatigue baissent trois fois plus vite.
- **Sauvetages et pertes** : un équipier retrouvé fait baisser le stress de tous (−0,15), un équipier secouru qui arrive aussi (−0,1). Un équipier emporté le fait monter (+0,12). Ces valeurs se règlent dans *Project Settings > Dispatch > Morale*.

## 5. Les moments en salle de commandes (plugin `CrewMoments`, réutilisable, et pont `DispatchCrewMoments`)

Ce qui rend le moral intéressant à jouer, ce ne sont pas des jauges à remplir mais des **moments** qui rapportent quelque chose :
- **Repas partagé**, à la table : coûte une ration par personne, joueur compris. Plus on est nombreux, mieux c'est. Une fois toutes les 8 h de jeu. C'est un vrai choix, puisque les vivres sont la ressource qui s'épuise.
- **Disques**, au tourne-disque : on trouve des disques en mission. Le premier passage l'ajoute à la collection pour de bon. Chaque disque a ses fans : Mara aime le jazz, Sofia et Bram la chanson.
- **Objets personnels**, aux casiers : on rapporte la photo de la fille de Sofia, les plaques d'Ilya, le carnet de Théo ou la figurine de Nadia. Le propriétaire est très soulagé, et il se confie.
- **Laisser dormir**, dans une couchette.

À chaque moment l'équipage parle, et **ces conversations rapportent** :
- **des codes** : l'armurerie (Ilya, 1907) et la pharmacie de l'infirmerie (Sofia, 0412). Ils passent par `Event.Knowledge.Learned` et ouvrent les serrures d'AccessControl ;
- **des pistes** : une chambre froide de secours (Théo), une réserve derrière le four (Théo) ;
- **un indice de sabotage** : le fusible de la sous-station B a été retiré à la main (Mara et Ilya) ;
- **les preuves contre la Mimique** : le nom de la navette de Nadia, la chanson de Bram.

Les scènes s'enchaînent selon qui est présent et ce qu'on sait déjà. Un même repas ne raconte pas la même chose avec ou sans Mara. Une fois les scènes d'histoire épuisées, il reste des scènes de banalités qui peuvent se répéter.

## 6. Mise en place

1. Compiler.
2. Dans l'éditeur : `py crew_moments_setup.py`, puis `py creature_setup.py` (Mimique) et `py dispatch_content.py` pour les lignes radio Panique, Fuite et Repos. Les assets existants ne sont pas écrasés : supprimer `DA_Creature_Mimic` pour qu'elle soit refaite, et `DA_DispatchRadio_FR` pour les nouvelles lignes radio.
3. Placer : la console d'interphone (Blueprint enfant d'`Intercom Station`, *Is Console*, boutons), des postes nommés dans les salles dont un près de chaque site de sauvetage, et les spots de moments (table, tourne-disque, casiers, couchettes). Placer aussi les disques et objets personnels dans le vaisseau. Détails dans `retouches-blueprint.md`.
4. Fournir les sons : sonnerie, décroché, raccroché, fond de ligne, chaîne d'effets de la Mimique et musiques des disques.

Console : `intercom.list`, `intercom.call Nadia [fake]`, `intercom.answer [Where|Who|Personal|hangup]`, `moments.list`, `moments.reset [all]`.

## 7. Critique et limites

- **Le joueur doit s'en souvenir lui-même.** Le jeu ne note pas « la navette s'appelle la Pétrel ». C'est voulu, la tension en dépend, mais un carnet de bord des confidences aiderait peut-être. À tester.
- **Ignorer un appel pendant une mission FPS** : le joueur ne peut pas répondre s'il est loin de la console. Il faut décider si les appels attendent son retour (plus juste) ou s'ils passent quand même (plus dur). Aujourd'hui ils passent.
- **Les réponses sans voix enregistrée.** « Je suis à {poste} » est générée en texte seul, alors que la Mimique rejoue de vraies voix. Si un vrai appel est muet et un faux est parlé, ça devient un indice involontaire. Il faut enregistrer les réponses principales.
- **Un équipier enfui** (fuite au Dispatch) est « disparu » dans sa zone, mais il n'appelle pas encore à l'interphone. Il faudra un petit pont Dispatch ↔ CrewRescue pour qu'un équipier enfui devienne un équipier perdu à aller chercher.
- **Le pianiste automate** (ServiceAutomata) pourrait remplacer le tourne-disque dans le salon. C'est un simple spot Music avec un automate à côté, à faire plus tard.
