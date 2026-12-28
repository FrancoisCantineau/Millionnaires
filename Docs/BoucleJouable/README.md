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
4. **Pendant ce temps**, le même terminal envoie l'équipage chercher des ressources.
5. **Le joueur sort.** Mara et MERIDIAN lui parlent à la radio, avec des sous-titres.
6. **Il répare** le relais : 20 secondes les mains prises, un bruit que les créatures entendent. Il peut
   lâcher, se cacher et reprendre où il en était.
7. **Le courant revient** dans la zone, la carte montre le chemin du retour.
8. **De retour**, la mission est réussie et la prime tombe dans ses poches.

Si quelqu'un d'autre règle la panne (une équipe du Dispatch, un panneau électrique), la mission s'arrête
quand le joueur n'est pas encore sorti ; s'il est dehors, il n'a plus qu'à rentrer. Si la mission est perdue
alors que la panne dure, elle revient au tableau de bord. Tout est sauvegardé.

## Mise en place

Après compilation, dans la console de l'éditeur :

1. `py dispatch_content.py`, `py sabotage_content.py` (les crédits) et `py onboarding_setup.py` (les voix),
   s'ils n'ont pas déjà été lancés.
2. `py missions_content.py` : crée `DA_Mission_SubstationB`, `DA_Mission_Test` et `DA_Terminal_ControlRoom`.
   `--overwrite` les refait, et efface les retouches faites à la main.
3. Essayer d'abord dans la baie **Mission et retour** de `L_TestGallery` (`py tg_build.py`).

À poser **à la main** dans le niveau (rien n'est généré par script) :

| Quoi | Où | Réglages |
|---|---|---|
| `Mission Area Volume` | Toute la salle de commandes | Area Tag `Area.ControlRoom` |
| `BP_Terminal` | Salle de commandes | Definition `DA_Terminal_ControlRoom`, Terminal Id `ControlRoom`, **Needs Power décoché** |
| `Repair Point` | Sous-station B, sur l'armoire du relais | Mesh au choix. Composant Repair : Repair Tag `Objective.SubstationB.Relay`, Problem Tag `Incident.Power`, Zone `Zone.Technical.Substation`, Repair Prompt « Réarmer le relais » |
| Composant `Mission Objective` | Sur ce même Repair Point | Objective Tag `Objective.SubstationB.Relay` (donne le repère et l'itinéraire sur la carte) |

La sous-station ne doit pas garder en plus un panneau électrique qui rallume la zone en une seconde :
il court-circuiterait la réparation.

## Ajouter une mission

1. Dupliquer `DA_Mission_SubstationB`. Changer le titre, le texte, l'objectif, `Linked Incident Tag`,
   `Linked Zone` et `Linked System` (la panne qui la déclenche ; un court-circuit qui laisse le courant ne compte pas encore), les répliques (`Cues`) et la prime.
2. L'ajouter dans Project Settings > Missions and Incidents > Incident Missions.
3. Poser le Repair Point et son composant Mission Objective.

## Où est quoi

| Morceau | Plugin |
|---|---|
| Missions, tableau, aggravation | `ShipMission` |
| Panne vers mission, et mission réussie vers panne réglée | `MissionShipWorldBridge` |
| Réparer sur place | `RepairPoints`, `RepairPointsShipWorldBridge`, `RepairPointsMissionBridge` |
| Missions sur un terminal | `TerminalsMissionBridge` |
| Dispatch sur un terminal | `TerminalsDispatchBridge` |
| Répliques à la radio, sous-titres | `MissionDialogueBridge`, `DialogueSystem`, `IntercomDialogueBridge` |
| Prime | `MissionShopBridge` |
| Sauvegarde | `MissionSaveBridge` |
| Tutoriel : pannes et première expédition | `OnboardingShipBridge`, `OnboardingDispatchBridge` |

Désactiver un de ces plugins retire son morceau et rien d'autre.

## Ce qui manque encore

- Le niveau lui-même : la boucle n'a de sens qu'avec une salle de commandes, un trajet et une sous-station.
- Les voix : les répliques sont des sous-titres. Mettre un son dans `Voice` de chaque cue quand elles existeront.
- Une offre Dispatch en mode FPS ne lance pas de mission FPS. Le terminal ne l'affiche pas.
- La prime est seulement de l'argent : pas encore de ressources ni d'objets.
- Les survivants et les équipiers à recruter parlent encore en texte de debug, pas en sous-titres.
- Les durées (20 s de réparation, 3, 6 et 9 minutes) et la prime de 150 sont des paris, à régler en jouant.
