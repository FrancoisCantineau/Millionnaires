# Équilibrage d'une partie entière

`Tools/Balance` joue des parties entières sans Unreal : horloge, incidents, équipage du Dispatch, réserves des zones, nids, végétation, météo, la Veilleuse, raccourcis, faim, missions de réparation à pied, armes et munitions, soins, relève après une mort, tout en même temps. **Ce sont des parties simulées, pas le jeu.** Les règles et les chiffres viennent du code et des configs. La façon de jouer est supposée (`Tools/Balance/profiles.py`) et reste à recaler sur de vraies parties.

## Lancer

```
python3 Tools/Balance/run_balance.py                      # 7 profils, 40 parties de 5 h chacun (moins d'une minute)
python3 Tools/Balance/run_balance.py --without meteo      # ce qu'un système change vraiment (aussi : campagne, releve, serres, vivres, talents)
python3 Tools/Balance/run_balance.py --trace 3 --profile equilibre   # le déroulé d'une partie
python3 Tools/Balance/run_balance.py --check              # code de sortie 1 si un objectif est manqué
```

Les valeurs sont relues à chaque lancement : défauts C++ dans les en-têtes, `Config/DefaultGame.ini`, tables des scripts de contenu. Changer un réglage puis relancer suffit. Seules les missions « Survivants » et « Purge », construites hors des tables, sont recopiées à la main dans `game_data.py`.

## Avant et après

Moyennes de 40 parties de 5 heures par profil. « Avant » est la branche de la PR 94, corrections C++ comprises.

| | Gestionnaire | Équilibré | Explorateur | Prudent | Téméraire | Débutant |
|---|---|---|---|---|---|---|
| Parties sans issue, avant | 98 % | 95 % | 40 % | 95 % | 93 % | 93 % |
| Parties sans issue, après | 0 % | 3 % | 0 % | 0 % | 3 % | 3 % |
| Temps passé dans des creux de plus de 5 min, avant | 19 % | 16 % | 18 % | 25 % | 25 % | 27 % |
| Temps passé dans des creux de plus de 5 min, après | 6 % | 4 % | 3 % | 8 % | 9 % | 9 % |
| Zones englouties à la fin (sur 18), avant | 15,5 | 13,2 | 8,4 | 15,1 | 12,8 | 15,6 |
| Zones englouties à la fin, après | 2,7 | 1,6 | 0,1 | 2,1 | 2,7 | 3,1 |

« Sans issue » : pendant la dernière heure presque personne ne peut partir, ou il reste moins de deux personnes, ou l'équipage n'a plus rien à manger et les zones non plus. Un septième profil, « absent », ne fait rien du tout : il sert à voir le vaisseau se dégrader seul.

## Ce qui n'allait pas

1. **Aucun problème n'apparaissait tout seul.** `RandomIncidents`, `Zones` et `PowerCutDefinition` étaient vides.
2. **La végétation gagnait toujours**, et gâtait jusqu'à 48 rations par jour et par zone. L'équipage en mange environ 5 en tout.
3. **Les nids atteignaient leur maximum (20)** dans toutes les parties.
4. **La végétation coupait les autres incidents** : ses propres incidents comptent dans la limite de 3 problèmes en cours.
5. **Réparer épuisait l'équipage** plus vite qu'il ne récupère : une créature sur la plupart des missions, puis la peur, les fuites et les disparus.
6. **La recherche de survivants visait une zone sans fiche** : trajet gratuit, danger nul. Et il fallait deux personnes, donc le dernier membre d'équipage ne pouvait plus chercher les autres.
7. **La surtension météo restait mineure pour toujours**, alors que le Dispatch ne répare que les coupures majeures.

## Réglages changés

Premier passage, avant les missions de réparation. La section du 29 décembre le complète.

| Sujet | Avant | Après |
|---|---|---|
| Incidents aléatoires | aucun | 5 sortes, 4,5 h de jeu en moyenne et 1,5 h au moins entre deux, 7 en cours au plus |
| Végétation : croissance / propagation par heure | 0,018 / 0,015 | 0,007 / 0,005 |
| Végétation : vivres gâtés par heure à plein | 2 | 0,12 |
| Végétation : danger à plein | 0,6 | 0,3 |
| Réparation d'une zone envahie | -0,12, tient 3 h | -0,25, tient 4 h |
| Nids : maximum par zone / en tout | 3 / 20 | 2 / 14 |
| Nids : propagation (spores / couvée) | 4 à 8 h / 8 à 14 h | 18 à 34 h / 30 à 50 h |
| Nids : frais et conserves mangés par jour et par point | 3 et 1 | 1 et 0,3 |
| Équipage : stress perdu / santé regagnée par jour | 0,25 / 0,35 | 0,4 / 0,5 |
| Équipage : refuse de partir à partir de | 0,85 de stress | 0,65 de stress |
| Équipage : chance de fuir, au-delà de 0,92 de stress | 35 % | 20 % |
| Poids du danger de la zone sur la réussite | 0,3 | 0,2 |
| Créature en mission : chance de base / par danger | 0,08 / 0,35 | 0,05 / 0,2 |
| Réussite de base des missions courantes et réparations | 0,45 à 0,6 | 0,55 à 0,65 (munitions, gravité et métro inchangés) |
| Survivants | 2 à 3 personnes, 0,5 | 1 à 3 personnes, 0,7, dans les suites |
| Serres : repousse par jour / maximum | 3 / 15 | 5 / 20 |
| Conserves au départ | 8 | 12 |
| Repas partagé, par personne | 1 ration | une demi-ration |

## Avec la serre, l'avarie et la faim (29 décembre, soir)

La simulation joue aussi la serre, le frais qui pourrit, les rations et la faim de l'équipage (`Docs/Vivres`). Cinq objectifs
étaient manqués au premier essai. **Il n'en reste aucun** sur les 40 parties qui ont servi à régler, ni sur 40 autres.
Désherber la serre ne brûle pas les nids qui s'y trouvent : seul le feu le fait.

| | Gestionnaire | Équilibré | Explorateur | Prudent | Téméraire | Débutant |
|---|---|---|---|---|---|---|
| Serre relancée | 100 % | 100 % | 100 % | 100 % | 85 % | 53 % |
| Rations poussées en 5 h | 39 | 42 | 39 | 33 | 17 | 8 |
| Rations avariées (réserves et zones) | 11 | 11 | 15 | 10 | 11 | 9 |
| Jours de vivres à la fin | 1,8 | 2,7 | 4,8 | 1,9 | 1,8 | 1,6 |
| Jours où l'équipage a faim | 0,1 | 0 | 0 | 0,1 | 0,4 | 1,3 |

| Réglage | Avant | Après | Pourquoi |
|---|---|---|---|
| Végétation dans la serre : vitesse | 1,5 | 1 | Elle étouffait la serre avant la deuxième récolte |
| Végétation dans la serre : maximum | 1 | 0,7 | Au-delà, elle coupait le courant de la serre et plus rien ne pouvait y repartir |
| Réserve de la serre qui repousse seule | 5 par jour, 20 au plus | plus du tout | Ce sont les bacs qui produisent. Sans le pont `HydroponicsZoneBridge`, l'ancienne règle revient |
| Bacs plantés ensemble | | décalés jusqu'à une demi-pousse | Six récoltes mûres le même jour, c'était trop, puis plus rien |
| Salades mûres avant de mourir | | 48 h de jeu | À moins, l'équipe arrivait souvent trop tard |

Supposé (`profiles.py`) : qui relance et entretient la serre, et quand le joueur choisit de rationner.
`--without serres` rend l'ancienne réserve, `--without vivres` retire l'avarie et la faim de l'équipage.

## Mise en place dans l'éditeur

1. `py incidents_content.py` crée les 4 nouveaux incidents (court-circuit, coupure, feu, fuite d'air). `py zero_gravity_setup.py` crée celui de la gravité.
2. `py dispatch_content.py --overwrite` remet les missions et les zones à jour si elles existent déjà. Cela écrase les retouches faites à la main sur ces assets.
3. `creature_nests_content.py` et `planet_weather_setup.py` gardent les assets existants. Si les scripts ont déjà tourné, supprimer d'abord `DA_Nest_Spores`, `DA_Nest_Couvee` et `DA_Incident_WeatherSurge`.
4. De même, `py campaign_content.py --overwrite` pour les délais des missions, et supprimer `DA_Service_Pharmacy` avant `py service_setup.py`. Rien de tout cela si le contenu n'a jamais été créé.

Pour tout retirer : vider `RandomIncidents` dans Project Settings > Ship World suffit à couper les incidents aléatoires.

## Ce que la simulation montre encore

- **Au-delà de 5 heures, rester au poste ne suffit plus.** Sur 9 heures, celui qui sort peu finit sans réserves et avec 5 ou 6 zones englouties. Il n'est pas bloqué, mais il doit aller tuer les cœurs lui-même. Cela correspond au principe « le temps avance et les problèmes s'aggravent », donc ce n'est pas corrigé.
- **La météo change peu le résultat d'une partie.** Elle sert surtout au rythme et à l'ambiance.
- **Le feu ne brûle pas les réserves** : aucun code ne relie `Incident.Fire` aux stocks des zones. Il ne laisse donc pas encore de trace durable.
- **Munitions** : le joueur part sans arme et ne trouve que ce que les zones contiennent. Il tire de 15 à 32 balles en 5 h. Si c'est trop dur en jeu : augmenter `Resource.Ammo` dans `dispatch_content.py`.
- **Faim du joueur** : à 2 points par heure et 30 points par ration, il mange toutes les 19 minutes environ. À vérifier en jeu.

## Avec la Veilleuse

Mêmes parties, avec puis sans elle (`--without veilleuse`). Elle ne change pas l'équilibre : les 4 objectifs manqués sont
les mêmes, et les parties sans issue restent à 2,5 % au plus.

- 5 visites par partie de 5 heures, un peu plus d'une coupure de courant laissée derrière elle, un nid brûlé dans une
  partie sur deux.
- Avec le réglage d'origine (15 % à chaque zone quittée), elle coupait le courant dans deux visites sur trois. Ramené à 3 %.
- Elle croise le joueur dans moins d'une partie sur deux. C'est peu pour une créature signature, mais les zones
  traversées à pied ne sont pas simulées : à mesurer en jeu.
- Ce qui se passe pendant la rencontre est supposé (`APEX_*` dans `profiles.py`). Ses trajets en métro ne sont pas simulés.

## Avec les raccourcis

Mêmes parties, avec puis sans eux (`--without raccourcis`). Ils ne changent pas l'équilibre : les 4 objectifs manqués
sont les mêmes, et les parties sans issue restent à 2,8 % au plus.

- De 5 à 9 raccourcis sur 14 ouverts en 5 heures, selon le profil. Les équipes et le joueur vont alors plus vite.
- Le gain passe surtout inaperçu dans les moyennes : le trajet n'est qu'une petite part d'une expédition ou d'une sortie.
  Leur intérêt est donc le confort et la découverte, pas la survie.
- Supposé (`SHORTCUT_*` dans `profiles.py`) : la chance d'en croiser un dans la zone visitée, et le temps pour l'ouvrir.
  Ceux que le joueur ouvre en chemin, dans les zones traversées, ne sont pas comptés, ni les pièces du monte-charge.

## Avec les missions de réparation, les armes et la relève (29 décembre)

La simulation joue maintenant aussi les neuf missions qui s'enchaînent, la fouille des casiers, l'usure et les balles des
armes, les soins et la relève par un autre membre d'équipage. Moyennes de 40 parties de 5 heures, avant puis après réglage.
Elle avait 4 objectifs manqués avec les anciennes règles ; en simulant tout, 18 étaient manqués. **Il n'en reste aucun**, et
aucun non plus sur 40 autres parties qui n'ont pas servi à régler.

| | Gestionnaire | Équilibré | Explorateur | Prudent | Téméraire | Débutant |
|---|---|---|---|---|---|---|
| Expéditions réussies (45 % visés, 33 % pour l'explorateur) | 46 → 49 % | 43 → 49 % | 38 → 46 % | 58 → 58 % | 32 → 35 % | 38 → 46 % |
| Réparations perdues | 35 → 12 % | 22 → 4 % | 16 → 3 % | 46 → 30 % | 17 → 4 % | 72 → 48 % |
| Problèmes en cours, en moyenne | 7,0 → 5,6 | 7,0 → 5,5 | 6,7 → 5,0 | 7,3 → 5,9 | 9,2 → 7,7 | 10,0 → 8,2 |
| Jours de vivres à la fin | 0,7 → 2,0 | 1,0 → 1,9 | 1,6 → 3,2 | 0,8 → 1,1 | 2,9 → 2,3 | 0,8 → 1,9 |
| Fois où le joueur tombe | 3,5 → 1,2 | 3,2 → 1,1 | 1,9 → 1,1 | 3,0 → 2,1 | 5,4 → 3,3 | 5,4 → 2,8 |
| Balles tirées | 19 → 20 | 25 → 29 | 36 → 32 | 7 → 15 | 22 → 16 | 21 → 32 |

### Chaque réglage, et pourquoi

| Réglage | Avant | Après | Pourquoi |
|---|---|---|---|
| Faim du joueur, par heure de jeu (`HungerComponent.cpp`) | 4 | 2 | Il mangeait 26 rations en 5 h, près de trois fois plus qu'un membre d'équipage, et vidait le vaisseau. Il en mange 13 |
| Pharmacie automatique : utilisations | 3 pour toute la partie | tant qu'il reste des médicaments | Rien ne guérit tout seul : au bout de 3 soins, un joueur blessé n'avait presque plus de recours |
| Pharmacie : médicaments par soin | 0,2 | 0,25 | Garder un vrai coût, puisque les utilisations ne sont plus comptées |
| Médicaments de l'infirmerie refaits par jour | 0 | 1,5 | Les équipes vidaient la réserve en une demi-heure, et le joueur n'avait plus rien |
| Temps avant de perdre une réparation | 9 à 40 min | 11 à 50 min (+25 %) | Aller, fouiller, réparer et revenir prend 5 à 10 min, avec deux missions ouvertes |
| Fenêtre la plus courte, quand une panne revient | 60 % | 75 % | Les dernières pannes n'étaient plus tenables |
| Répit après une réparation | 2 à 4 min | 3 à 5 min | Le temps de manger, se soigner, regarder le tableau |
| Mission suivante sans réparation / au plus tôt | 8 / 4 min | 10 / 6 min | Même raison |
| Accélération à chaque mission perdue | -8 % | -3 % | Perdre faisait venir plus de missions, donc perdre davantage |
| Réussite de base des réparations du Dispatch | 0,5 à 0,65 | 0,55 à 0,75 | Courant, feu et végétation +0,1, le reste +0,05 : c'est ce qui laissait traîner les problèmes |
| Réparation refusée ou ratée, proposée de nouveau après | 60 s | 30 s | Même raison |
| Brûler la végétation d'une zone | -0,25, tient 4 h | -0,35, tient 6 h | Deux zones à cœur restaient en panne presque sans arrêt |
| Problèmes en cours au-delà desquels le hasard attend | 7 | 6 | Les missions en ajoutent déjà deux |

Les objectifs d'avant n'ont pas bougé, sauf un : le débutant voit 5 problèmes de hasard au moins au lieu de 10. Le hasard
attend quand deux missions sont ouvertes, et c'est voulu, puisqu'il est déjà débordé. Les objectifs sur les réparations perdues, la relève et les armes sont
nouveaux, donc choisis ici : voir `TARGETS` dans `run_balance.py`.

### Ce que cela suppose

- **Deux objets à poser** : une caisse de soins dans la salle de commandes et la pharmacie à l'infirmerie (`Docs/MiseEnPlace`,
  partie 6). Sans aucune des deux, le joueur tombe deux à trois fois plus et des objectifs sont de nouveau manqués. Avec une seule, le jeu tient à peu près.
- **Une trousse de soin rend 25 points de vie.** `DA_Health` ne contient aucun chiffre : elle suit le défaut de `HealthEffect.h`.
- **La visée, l'esquive, le nombre de créatures et la fouille sont supposés** (majuscules de `first_person.py` et `profiles.py`). Ce sont les premiers
  chiffres à remplacer par des mesures : durée d'une sortie, combats, points de vie perdus, balles tirées.
- **Quelques objectifs passent de justesse** : problèmes en cours du prudent, parties sans issue du gestionnaire (2 sur 40), réparations perdues du débutant.

## Avec les talents de l'équipage

La simulation joue aussi les métiers, talents, peurs, expérience, blessures et affinités (`Docs/Talents`). **Aucun objectif manqué**, sur
40 et sur 160 parties par profil. Les anciens objectifs n'ont pas bougé. Moyennes de 160 parties, sans puis avec les talents :

| | Gestionnaire | Équilibré | Explorateur | Prudent |
|---|---|---|---|---|
| Écart de chances entre le meilleur et le pire choix | 9 puis 12 points | 10 puis 14 | 10 puis 13 | 9 puis 13 |
| Missions réussies | 49 % puis 53 % | 49 % puis 53 % | 46 % puis 50 % | 60 % puis 63 % |

Le reste (vivres, pannes, pertes) change peu : les talents récompensent surtout ceux qui choisissent bien leur équipe. Trois objectifs sont
nouveaux, donc choisis ici : cet écart (11 à 20 points), les blessures (3 à 14 par partie) et le niveau moyen à la fin (2 à 4,5).

| Réglage | Premier essai | Retenu | Pourquoi |
|---|---|---|---|
| Points par niveau | 3 | 8 | Tout le monde était presque au maximum avant la fin |
| Vie perdue qui laisse une blessure | 30 % | 40 % | 21 blessures par partie, une corvée. Il en reste 7 à 10 |
| Lien gagné en réussissant / perdu en ratant | 0,08 / 0,05 | 0,05 / 0,04 | Tout le monde devenait ami |
| Peurs | -5 à -8 % | -12 à -14 % | Le choix ne pesait que 1 à 2 points de plus que sans talents |

## Limites

Le sabotage, le métro, le télépilotage, les coéquipiers enfermés et les améliorations ne sont pas simulés. Les combats, les trajets à pied et le butin du joueur sont des suppositions. Avec moitié moins ou moitié plus de combats, ou une mortalité doublée, les parties sans issue restent rares (12 % au plus, sur 16 parties par profil, mesuré avant le 29 décembre).
