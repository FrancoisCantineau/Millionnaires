# La boucle jouable : salle de commandes, réparation, retour

L'objectif immédiat du pitch. Cette page dit comment la boucle s'enchaîne, ce qu'il faut poser à la main
dans le niveau, et ce qui manque encore.

## Le déroulé

1. **Une panne arrive** dans une zone (`Incident.Power`) : tutoriel, incident aléatoire, sabotage, script ou
   `ship.powercut`. Le temps commence à courir à cet instant, pas quand le joueur part.
2. **Le tableau de bord** (un terminal de la salle de commandes) montre la mission liée à cette zone, avec
   l'ancienneté du problème. Si aucune autre mission n'est en cours, elle démarre d'elle-même. Sinon elle
   attend, et le joueur choisit. Il peut changer d'avis tant qu'il n'est pas sorti.
3. **Attendre coûte.** Les étapes d'aggravation tombent même en salle de commandes : ici la coursive
   technique lâche à 6 minutes, donc le trajet se fait dans le noir. Pas de compte à rebours, pas de game over.
4. **Y aller ou déléguer.** La même panne apparaît aussi en « ÉQUIPAGE : ... ». Ouvrir la fiche, choisir qui
   part et avec quoi, envoyer. La mission du joueur est alors mise de côté avec le nom de ceux qui s'en
   chargent. S'ils échouent, elle lui revient. S'il répare avant eux, ils font demi-tour.
   Le même terminal envoie aussi l'équipage chercher des ressources (voir « L'équipage » plus bas).
5. **Le joueur sort.** Mara et MERIDIAN lui parlent à la radio, avec des sous-titres.
6. **Il répare** le relais : 20 secondes les mains prises, un bruit que les créatures entendent. Il peut
   lâcher, se cacher et reprendre où il en était.
7. **Le courant revient** dans la zone, la carte montre le chemin du retour.
8. **De retour**, la mission est réussie et la prime tombe dans ses poches.

Si quelqu'un d'autre règle la panne (une équipe du Dispatch, un panneau électrique), la mission s'arrête
quand le joueur n'est pas encore sorti ; s'il est dehors, il n'a plus qu'à rentrer. Si la mission est perdue
alors que la panne dure, elle revient au tableau de bord. Tout est sauvegardé.

## L'équipage

- **Fiche d'expédition** : la meilleure équipe est déjà cochée (Entrée deux fois pour l'envoyer). Haut et bas
  pour se déplacer, Entrée pour cocher, droite pour armer quelqu'un depuis l'armurerie. Les chances et leurs
  raisons changent en direct.
- **« J'y vais moi-même »** : proposé pour les vivres, les reconnaissances et les pannes qui ont une mission.
  Pour des vivres : aller dans la zone, en ramener, les déposer sur le terminal.
- **Aller plus loin** : quand plus aucun endroit connu n'a ce qu'on demande, une reconnaissance est ajoutée au
  tableau. La réussir, ou entrer soi-même dans la zone, la rend accessible aux expéditions.
- **À la radio** : ceux qui sont dehors parlent pendant que le joueur est en mission.
- **Comptes rendus** : ce qu'ils ont ramené, qui est blessé ou perdu. Un compte rendu non lu est signalé sur la
  première page.
- **Déposer, reprendre** : les vivres trouvés nourrissent l'équipage, les armes codées trouvées l'arment.

## Mise en place

Après compilation, dans la console de l'éditeur :

1. `py dispatch_content.py`, `py sabotage_content.py` (les crédits) et `py onboarding_setup.py` (les voix),
   s'ils n'ont pas déjà été lancés.
2. `py dispatch_supplies_content.py` (après `apply_retouches.py` et `upgrades_content.py`) : rations, trousses,
   piles et matériaux deviennent des réserves pour l'équipage, et trois objets servent à l'armer.
3. `py missions_content.py` : crée `DA_Mission_SubstationB`, `DA_Mission_Test` et `DA_Terminal_ControlRoom`.
   `--overwrite` les refait, et efface les retouches faites à la main.
   Si `DA_Terminal_ControlRoom` existe déjà, `--overwrite` est nécessaire pour avoir les nouvelles pages.
4. Essayer d'abord dans la baie **Mission et retour** de `L_TestGallery` (`py tg_build.py`).

À poser **à la main** dans le niveau (rien n'est généré par script) :

| Quoi | Où | Réglages |
|---|---|---|
| `Mission Area Volume` | Toute la salle de commandes | Area Tag `Area.ControlRoom` |
| `BP_Terminal` | Salle de commandes | Definition `DA_Terminal_ControlRoom`, Terminal Id `ControlRoom`, **Needs Power décoché** |
| `Repair Point` | Sous-station B, sur l'armoire du relais | Mesh au choix. Composant Repair : Repair Tag `Objective.SubstationB.Relay`, Problem Tag `Incident.Power`, Zone `Zone.Technical.Substation`, Repair Prompt « Réarmer le relais » |
| Composant `Mission Objective` | Sur ce même Repair Point | Objective Tag `Objective.SubstationB.Relay` (donne le repère et l'itinéraire sur la carte) |

Pour les sorties du joueur (vivres, reconnaissance), chaque zone visée doit avoir son `Zone Volume` dans le
niveau, et des conteneurs pour les vivres. Sans volume, la fiche dit qu'il n'y a pas de chemin pour lui.

La sous-station ne doit pas garder en plus un panneau électrique qui rallume la zone en une seconde :
il court-circuiterait la réparation.

## Ajouter une mission

1. Dupliquer `DA_Mission_SubstationB`. Changer le titre, le texte, l'objectif, `Linked Incident Tag`,
   `Linked Zone` et `Linked System` (la panne qui la déclenche ; un court-circuit qui laisse le courant ne compte pas encore), les répliques (`Cues`) et la prime.
2. L'ajouter dans Project Settings > Missions and Incidents > Incident Missions.
3. Poser le Repair Point et son composant Mission Objective.
4. Pour qu'une équipe puisse régler le même problème : Project Settings > Dispatch and Missions > Same Problems
   (courant, incendie, brèche et gravité y sont déjà).

## Où est quoi

| Morceau | Plugin |
|---|---|
| Missions, tableau, aggravation | `ShipMission` |
| Panne vers mission, et mission réussie vers panne réglée | `MissionShipWorldBridge` |
| Réparer sur place | `RepairPoints`, `RepairPointsShipWorldBridge`, `RepairPointsMissionBridge` |
| Missions sur un terminal | `TerminalsMissionBridge` |
| Dispatch sur un terminal | `TerminalsDispatchBridge` |
| Même problème pour l'équipe et le joueur, sorties en personne | `DispatchMissionBridge` |
| L'équipage à la radio | `DispatchDialogueBridge` |
| Vivres et armes du joueur vers l'équipage | `DispatchInventoryBridge` |
| Répliques à la radio, sous-titres | `MissionDialogueBridge`, `DialogueSystem`, `IntercomDialogueBridge` |
| Prime | `MissionShopBridge` |
| Sauvegarde | `MissionSaveBridge` |
| Tutoriel : pannes et première expédition | `OnboardingShipBridge`, `OnboardingDispatchBridge` |

Désactiver un de ces plugins retire son morceau et rien d'autre.

## Ce qui manque encore

- Le niveau lui-même : la boucle n'a de sens qu'avec une salle de commandes, un trajet et une sous-station.
- Les voix : les répliques sont des sous-titres. Mettre un son dans `Voice` de chaque cue quand elles existeront.
- Seule la panne de courant a une mission à faire soi-même. Incendie, brèche et gravité restent pour l'équipage.
- Purges de nids, secours et survivants ne se font pas encore en personne depuis le terminal.
- Les armes du joueur ne sont pas des objets d'inventaire : il ne peut pas les confier à l'équipage. Il lui
  apporte des armes codées, inutilisables par lui.
- Les survivants et les équipiers à recruter parlent encore en texte de debug, pas en sous-titres.
- Les durées (20 s de réparation, 3, 6 et 9 minutes) et la prime de 150 sont des paris, à régler en jouant.
