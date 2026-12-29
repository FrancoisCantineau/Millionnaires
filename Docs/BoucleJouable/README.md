# La boucle jouable : salle de commandes, réparation, retour

L'objectif immédiat du pitch. Cette page dit comment la boucle s'enchaîne, ce qu'il faut poser à la main
dans le niveau, comment les missions s'enchaînent, et ce qui manque encore.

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
3. `py incidents_content.py`, `py upgrades_content.py` (les pièces) s'ils n'ont pas été lancés, puis
   `py campaign_content.py` : les neuf autres missions, leurs pannes, leurs réparations et leur enchaînement.
4. Essayer d'abord dans les baies **Mission et retour** et **Missions qui s'enchaînent** de `L_TestGallery`
   (`py tg_build.py`).

À poser **à la main** dans le niveau (rien n'est généré par script) :

| Quoi | Où | Réglages |
|---|---|---|
| `Mission Area Volume` | Toute la salle de commandes | Area Tag `Area.ControlRoom` |
| `BP_Terminal` | Salle de commandes | Definition `DA_Terminal_ControlRoom`, Terminal Id `ControlRoom`, **Needs Power décoché** |
| `Repair Point` | Sous-station B, sur l'armoire du relais | Mesh au choix. Composant Repair : Repair Tag `Objective.SubstationB.Relay`, Problem Tag `Incident.Power`, Zone `Zone.Technical.Substation`, Repair Prompt « Réarmer le relais » |
| Composant `Mission Objective` | Sur ce même Repair Point | Objective Tag `Objective.SubstationB.Relay` (donne le repère et l'itinéraire sur la carte) |

La sous-station ne doit pas garder en plus un panneau électrique qui rallume la zone en une seconde :
il court-circuiterait la réparation.

**Une mission n'arrive que si ses objectifs sont posés dans le niveau** (réglage `Only Placed Missions`). On
peut donc poser les missions une par une : l'enchaînement saute celles qui n'y sont pas encore.

## Les missions qui s'enchaînent

Neuf missions suivent la sous-station B, de plus en plus loin dans le vaisseau. Le plugin `MissionCampaign`
choisit laquelle arrive : la plus proche d'abord, deux ouvertes au plus. Après une réparation, 2 à 4 minutes de
répit. Sans réparation, la suivante arrive quand même après 8 minutes.

| Mission | Zone | Ce qui la rend différente | Temps | Si personne n'y va |
|---|---|---|---|---|
| Sous-station B | Sous-station B | Un relais, dans le noir | 40 min | L'atelier s'éteint aussi, elle reste à faire |
| Ventilation | Pont technique des quartiers | Trois registres, dans l'ordre qu'on veut | 17 min | Zones plus dangereuses |
| Feu en cuisine | Cuisines | Le gaz d'abord, puis l'extinction. Très court | 9 min | Vivres brûlés, puis **Suie dans les gaines** |
| Chambre froide | Chambre froide | Purge bruyante, puis module à changer (pièces) | 18 min | Frais perdu, puis **Congélateur de secours** |
| Pompes des serres | Serres | Trois vannes à tenir fermées ensemble (45 s) | 18 min | Cultures et eau perdues, puis **Condenseurs** |
| Fissures dans la soute | Soute cargo | Plaques à souder (ferraille), le travail le plus bruyant | 15 min | La moitié des réserves de la soute |
| Moteur auxiliaire | Machines | Isoler, changer deux injecteurs (pièces), deux démarreurs ensemble (30 s) | 25 min | Les ponts passagers s'éteignent |
| *Suie dans les gaines* | Gaines techniques | En rampant, deux filtres (ruban) | 16 min | La moitié des médicaments |
| *Congélateur de secours* | Soute cargo | Loin, avec des pièces | 20 min | Le reste du frais |
| *Condenseurs* | Machines | Deux condenseurs (pièces mécaniques) | 20 min | Eau rationnée |

En italique : elles n'arrivent que si la mission qui les cause a été perdue.

- **Le temps est limité, mais il n'y a ni chrono ni game over.** Le tableau de bord dit « ça tient », « moins de
  10 min », « moins de 5 min ». Mara ou MERIDIAN préviennent vers la fin. Si le joueur est déjà en route quand le
  temps est écoulé, il a deux minutes de sursis. Une mission perdue coûte quelque chose pour de bon et la partie continue.
- **Les pièces viennent des réserves finies des zones**, les mêmes que pour le Dispatch et l'établi. Le tableau dit
  quoi prévoir, combien on en a sur soi, et quelles zones connues en ont encore. Les plus proches se vident, il faut aller plus loin.
- **Sans pièces, on peut bricoler** : deux fois plus long, et la panne revient 10 à 15 minutes plus tard. On n'est donc jamais bloqué.
- **Les pannes reviennent** 25 à 45 minutes après leur fin, avec un peu moins de temps à chaque fois.
- Une panne réglée par une équipe du Dispatch compte comme réparée. Le Dispatch sait régler le feu, les fuites et le
  courant, pas encore la ventilation, le froid, l'eau, la fumée ni le moteur.

### À poser à la main

Un `Repair Point` par ligne, avec le **même tag** à deux endroits : `Repair Tag` du composant Repair, et `Objective Tag`
d'un composant `Mission Objective` ajouté sur l'acteur. Régler aussi le mesh et la `Zone`. Laisser `Problem Tag`
**vide**. Le reste (texte, durée, bruit, pièces, vannes liées) vient tout seul de la recette `DA_Repair_*`.

| Mission | Zone | Tags |
|---|---|---|
| Ventilation | `Zone.Quarter.Tech` | `Objective.Ventilation.DamperA`, `DamperB`, `DamperC` |
| Feu en cuisine | `Zone.Food.Kitchen` | `Objective.KitchenFire.Gas`, `SprinklerA`, `SprinklerB` |
| Suie dans les gaines | `Zone.Technical.Ducts` | `Objective.Smoke.FilterA`, `FilterB` |
| Chambre froide | `Zone.Food.ColdStorage` | `Objective.ColdStorage.Purge`, `Compressor` |
| Congélateur de secours | `Zone.Cargo` | `Objective.Freezer.Start` |
| Pompes des serres | `Zone.Food.Hydroponics` | `Objective.Hydroponics.ValveA`, `ValveB`, `ValveC` |
| Condenseurs | `Zone.Engine` | `Objective.Condensers.A`, `B` |
| Fissures dans la soute | `Zone.Cargo` | `Objective.CargoHull.PlateA`, `PlateB` |
| Moteur auxiliaire | `Zone.Engine` | `Objective.Engine.Isolate`, `InjectorA`, `InjectorB`, `StarterA`, `StarterB` |

Pour les vannes et démarreurs à tenir ensemble : moins de 10 secondes de course entre deux, et de préférence hors
de vue l'un de l'autre. Le feu ferme les portes de sa zone au bout de 5 minutes : laisser un passage sans porte automatique.
L'enchaînement ne démarre seul que dans `L_TestProcedural1` (Project Settings > Mission Campaign > Maps).

### Régler le rythme

Tout est dans les tables de `Content/Python/campaign_content.py`, ou dans `DA_Campaign_Main` une fois créé. Après un
changement : `python3 Tools/Balance/campaign_sim.py` joue 60 parties de 3 heures pour cinq façons de jouer, et signale
une mission infaisable ou un creux trop long. Commandes en jeu : `campaign.status`, `campaign.open <mission>`,
`campaign.lose <mission>`, `campaign.start`, `campaign.stop`.

## Ajouter une mission

1. Dupliquer `DA_Mission_SubstationB`. Changer le titre, le texte, l'objectif, `Linked Incident Tag`,
   `Linked Zone` et `Linked System` (la panne qui la déclenche ; un court-circuit qui laisse le courant ne compte pas encore), les répliques (`Cues`) et la prime.
2. L'ajouter dans Project Settings > Missions and Incidents > Incident Missions.
3. Poser le Repair Point et son composant Mission Objective.
4. Pour l'enchaîner aux autres : une ligne de plus dans `DA_Campaign_Main` (ou dans la table `NODES` du script).
   Dans ses effets de mission perdue, terminer sa panne, sinon la mission revient aussitôt.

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
| Enchaînement, temps limité, missions perdues | `MissionCampaign` |
| Ses effets : pannes, réserves et danger des zones | `MissionCampaignShipWorldBridge`, `MissionCampaignZoneBridge` |
| Pièces prises dans l'inventaire, où en trouver | `RepairPointsInventoryBridge`, `RepairPointsZoneBridge` |
| Sauvegarde | `MissionSaveBridge`, et `MissionCampaign` pour l'enchaînement |
| Tutoriel : pannes et première expédition | `OnboardingShipBridge`, `OnboardingDispatchBridge` |

Désactiver un de ces plugins retire son morceau et rien d'autre.

## Ce qui manque encore

- Le niveau lui-même : la boucle n'a de sens qu'avec une salle de commandes, un trajet et une sous-station.
  Les neuf autres missions attendent leurs zones, à construire à la main.
- Les voix : les répliques sont des sous-titres. Mettre un son dans `Voice` de chaque cue quand elles existeront.
- Une offre Dispatch en mode FPS ne lance pas de mission FPS. Le terminal ne l'affiche pas.
- La prime est seulement de l'argent : pas encore de ressources ni d'objets.
- Les survivants et les équipiers à recruter parlent encore en texte de debug, pas en sous-titres.
- Les durées (20 s de réparation, 3, 6 et 9 minutes) et la prime de 150 sont des paris, à régler en jouant.
  Ceux de l'enchaînement ont seulement été simulés.
