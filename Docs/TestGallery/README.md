# Galerie de test (L_TestGallery)

Une map moche mais complète pour tout tester, système par système. Ce n'est pas du level design :
des cubes du moteur, une lampe par baie, des panneaux qui disent quoi vérifier et quelles commandes
console taper. Elle est construite par script et se reconstruit à volonté.

## Construire

1. Lancer d'abord les scripts de contenu : `py setup_game.py` les passe tous dans le bon ordre
   (`Docs/MiseEnPlace/README.md`). L'ordre est écrit dans `Content/Python/game_setup/order.py`.
2. `py tg_build.py` : crée ou reconstruit `/Game/40-Levels/Test/L_TestGallery` et la sauvegarde
   (`--nosave` pour essayer sans sauvegarder). Tout ce que le script pose porte le tag `TestGallery`
   et est supprimé au passage suivant : ne rien construire à la main dans la map, ou sans ce tag.
3. Lire `Saved/TestGallery/report.txt` : une ligne `[todo]` = une retouche à faire à la main
   (listées aussi plus bas), `[warn]` = une classe ou un asset absent (plugin désactivé, script de
   contenu pas lancé).
4. Play depuis la baie d'accueil. Ouvrir la console (`²` ou `~`).

## Plan

Un couloir central (10 m de large) avec 16 baies au nord (le vaisseau) et 15 au sud (les systèmes).
Chaque baie fait 14 × 12 m, 6 m sous plafond, et a sa propre zone `Zone.Test.<Baie>` : n'importe quel
`ship.powercut Zone.Test.<Baie>` ou incident peut la viser sans toucher au reste.

| Nord (le vaisseau) | Sud (les systèmes) |
|---|---|
| Accueil (départ, commandes générales) | Casiers et loot |
| Lumière et lampe (baie noire, piles) | Magasin (vitrine à bras) |
| Courant, alarmes, incidents | Automates et distributeurs |
| Portes et accès (code 1907) | Interphone et Mimique |
| Ascenseur, cloison, grille, vide-ordures | Survivants barricadés |
| Échelle, passage bas, sauts | Sabotage et enquête |
| Gravité instable | Équipier perdu (salle à clé) |
| Météo de Saturne | Établi et améliorations |
| Métro (pupitre de gare, réseau à la console) | Moments d'équipage |
| Mission et retour | Créatures (4 enclos) |
| Infirmerie et relais d'équipage | Dispatch et carte du vaisseau |
| Terminaux rétro | Drone télépiloté |
| Nids de créatures | Vaisseau organique |
| Missions qui s'enchaînent | La Veilleuse (créature signature) |
| Raccourcis à ouvrir | Armes |
| Histoire du vaisseau | |

## Quoi vérifier, baie par baie

- **Accueil** : `clock.status`, `clock.scale 20`, `atmo.tension.debug 1`, `onboarding.list`.
- **Lumière** : la leçon « La lampe » s'ouvre dans le noir ; laisser la batterie descendre sous 15 %
  ouvre « Les piles » ; ramasser et utiliser une pile la ferme (`Event.Flashlight.Recharged`).
  `weather.glitch 1 5` fait grésiller la lampe.
- **Courant** : `ship.powercut Zone.Test.Power` éteint lampes et haut-parleur, l'alarme passe sur
  batterie ; le panneau rallume. `ship.incidents`, `ship.escalate`, `ship.randomincident`.
- **Portes** : porte gauche automatique, figée pendant une coupure ; porte droite verrouillée, la note
  apprend `Knowledge.Code.Armory`.
- **Passages** : ascenseur à deux arrêts (coupure pendant le trajet = bloqué, trappe de secours) ;
  `passage.seal Zone.Test.Passages`, manivelle bruyante, `passage.unseal` ; grille vissée côté
  couloir, défonçable de l'intérieur ; vide-ordures depuis la mezzanine, sans retour.
- **Traversal** : l'échelle ouvre la leçon « Les échelles » (`Event.Traversal.Started`, `Ladder`) ;
  passage bas = « Passer en dessous » ; blocs pour sauter.
- **Gravité** : `gravity.set Zone.Test.Gravity off|unstable|normal`, `ship.gravityfail Zone.Test.Gravity major`
  puis réparer au générateur ; caisses qui flottent puis retombent ; recul des armes ; chocs.
  Leçon « Sans gravité ». Combinaison : `upgrade.give Upgrade.Suit.Thrusters`.
- **Météo** : `weather.force DA_Weather_LightningStorm 0`, `weather.strike 1`, `weather.list`.
- **Mission** : `ship.powercut Zone.Test.Mission` fait arriver la mission au terminal `TG_Dashboard` ; sortir de
  la zone de départ, réparer le relais, revenir. `mission.advance 600` (escalade), `mission.take 1`, `repair.list`.
- **Missions qui s'enchaînent** : `campaign.start DA_Campaign_Test`. Deux vannes à bloquer en moins de 20 s (la
  première clignote de plus en plus vite puis se rouvre). Ne rien faire 90 s : perdue, la mission suivante arrive.
  Purger d'abord, puis changer le module avec les pièces au sol ; sans elles, bricoler, et la panne revient au
  bout d'une minute. `campaign.status`, `campaign.lose Hold`, `mission.status`, `repair.list`.
- **Raccourcis** : porte barrée côté fond (contourner), échelle à décrocher de la mezzanine, deux caisses à dégager,
  ascenseur hors service jusqu'à la réparation du relais. `shortcut.list`, `shortcut.reset`, `shortcut.way`.
- **Histoire** : lire les quatre pages (une page à l'écran, elle se repose en s'éloignant ou en réutilisant l'objet), puis le poste de
  sécurité, puis « Dossier de bord » sur le second terminal. `story.find all`, recouper les sept questions. Détails : `Docs/Histoire/README.md`.
- **Infirmerie** : `crew.allow 1`, `test.damage 200` (un autre équipier reprend), fouiller puis porter le
  corps avec la touche d'interaction, l'allonger sur le lit (l'équipier est sauvé). `crew.wakeup`.
  Détails : `Docs/Releve/README.md`.
- **Loot** : casier fixe, casier tiré des stocks de zone, casier verrouillé ; leçon « Fouiller ».
- **Magasin** : achat, le bras va chercher l'objet ; coupure = vitrine arrêtée.
- **Automates** : `service.list`, `service.request all <Id>`, `service.malfunction all 20`,
  coupure de zone (batterie, gel, redémarrage).
- **Interphone** : `intercom.call Nadia`, puis `intercom.call Nadia fake` (Mimique), `intercom.answer Where`.
- **Survivants** : frapper à la porte, marchander (`survivors.list`, `survivors.trust Lenoir 0.5`).
- **Sabotage** : `sabotage.start`, `sabotage.act`, courir au site pendant la préparation, tableau,
  cartes des suspects (appuyer deux fois = accuser), `sabotage.status`.
- **Équipier perdu** : salle verrouillée, clé dans le casier `Crew.KeyHolder`, `rescue.list`.
- **Établi** : matériaux au sol, améliorations lampe / armes / combinaison, `upgrade.list`.
- **Moments** : repas, musique, souvenir, repos ; `moments.list`.
- **Créatures** : enclos fermés ; lampe sur le Lightbound ; `creature.Aggression 1`. « La Chose » ne vient plus
  seule : `creature.Signature` la fait venir.
- **Dispatch** : écran de la carte ; `dispatch.status`, `dispatch.offer Resource.Food`, `dispatch.send`,
  `dispatch.skip 120`. Pont incidents : `ship.gravityfail Zone.Test.Gravity major` crée l'offre
  « Relancer la gravité » ; une réussite résout l'incident.
- **Terminaux** : `terminal.list` ; messagerie, dossier de Brandt (code sur la photo posée à côté),
  compte brandt, caméras Cam1/Cam2, porte de coursive et armurerie ; `ship.powercut Zone.Test.Terminals`
  éteint l'écran ; `terminal.signal TG_Terminal 0.2` brouille.
- **Drone** : prendre la manette, utiliser le poste ; le drone grimpe aux murs et au plafond, entre dans
  la salle fermée par le trou au ras du sol, saisit la caisse ; `remote.battery 0.1`, `remote.damage 50`,
  `remote.recover`. `ship.powercut Zone.Test.Drone` éteint le poste et coupe le lien (pont
  RemoteOperationShipWorldBridge).
- **Métro** : au pupitre, remettre la Gare centrale en service (`metro.list` avant et après) ; pendant
  `ship.powercut Zone.Quarter.Station` le pupitre refuse. `metro.damage l92` et `metro.break rame_a`
  créent un incident et une offre Dispatch. Les rames se testent dans `L_TestProcedural1`.
- **Nids** : `nests.debug 1` ; spores à gauche, couvée mature à droite (un Listener sort quand on a le
  dos tourné), site libre au milieu (`nests.grow 12`). `growth.set Zone.Test.Nests 1` accélère les nids,
  `growth.scorch Zone.Test.Nests 0.5` les brûle.
- **Vaisseau organique** : `growth.set Zone.Test.Growth 0.1`, `0.35`, `0.55` : le cœur, la membrane qui
  pousse puis bloque, le panneau qui cède. Le trou doit laisser passer le joueur (accroupi). Rester dans la
  porte pendant la pousse : la membrane ne durcit qu'une fois la place libre. À 0,55, incident et offre
  Dispatch « Brûler la végétation ».
- **La Veilleuse** : `apex.debug 1`, puis `apex.near` : les lampes et la lampe torche montent pendant 25 à
  45 s, puis elle arrive par le couloir. Lampe allumée, elle vient ; éteinte dans la pièce noire, elle
  tâtonne puis s'éloigne. La baladeuse (interagir) l'attire et l'occupe. `ship.powercut Zone.Test.Apex` :
  affamée, elle part en 30 s. Détails : `Docs/Veilleuse/README.md`.
- **Serre et vivres** : relancer au pupitre (20 s, bruyant), `hydro.advance 16`, `hydro.ripen`, récolter ; verser du compost.
  `ship.powercut Zone.Food.Hydroponics` éteint les rampes. `food.status`, `food.rations 2`, `food.hunger 0.8`, `food.spoil 3`.
  Trois bacs sur les six. Détails : `Docs/Vivres/README.md`.
- **Discrétion** : ouvrir la porte accroupi, puis debout ; lancer une boîte (C) ; se cacher dans le casier et sous la table, retenir son
  souffle (A) ; tamiser la lampe (W), tourner la dynamo (B). Détails : `Docs/Discretion/README.md`.
- **Armes** : ramasser deux armes et des balles, tirer, `weapons.wear 0.2` puis tirer jusqu'à l'enrayage (R),
  laisser une arme au râtelier, la reprendre. Détails : `Docs/Armes/README.md`.

## Retouches à la main après construction (aussi dans le rapport)

- GameMode de la map : vérifier qu'il fait apparaître `BP_MillionnairePlayerBase`.
- Volumes à pinceau (gravité, territoire des créatures) : si le rapport le demande, régler leur taille
  dans *Brush Settings*.
- Porte verrouillée de la baie Portes : ajouter un composant *Access Lock* (code `Knowledge.Code.Armory`).
- Vide-ordures : tirer la fin de sa spline jusqu'au sol de la baie.
- Conduit et rebord (traversal) : poser les versions Blueprint (il leur faut leur Context Data).
- Météo : ouvrir une fenêtre dans le mur du fond pour voir Saturne, matériau de coque du rig.
- Survivants : un PNJ avec un composant *Survivor* (`DA_Survivor_Lenoir`) dans la planque.
- Équipier perdu : *Roster* du directeur, *Key Item* du site.
- Magasin : un *Catalog* sur la vitrine, des crédits au joueur.
- Casiers : un mesh si le C++ n'en donne pas ; stocks de `Zone.Test.Loot` pour le casier de zone.
- Métro : si le rapport le demande, ajouter un composant *Metro Service Panel* sur la gare de la baie. Les rames se testent dans `L_TestProcedural1` tant qu'il n'existe pas de Blueprint de ligne réutilisable.

## Ajouter une baie

Une fonction `def ma_baie(bay)` dans `bays_world.py` ou `bays_systems.py` (repère local `bay.L(dx, dy, z)`,
`dy` = profondeur), une ligne dans `NORTH` ou `SOUTH` de `build.py`, un tag `Zone.Test.<Nom>` dans
`Config/Tags/TestGallery.ini`. Baie Drone : lancer `py remote_operation_setup.py` avant (poste, drone, voiturette, manette). Baie Terminaux : lancer `py terminals_content.py` avant `py tg_build.py`, puis ajouter à la main un composant Access Lock sur la porte « Armory » (aucun acteur natif n'en porte) et vérifier les Linked Actors du terminal (Door, Armory, Cam1, Cam2).
