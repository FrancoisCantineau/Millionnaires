# Équilibrage d'une partie entière

`Tools/Balance` joue des parties entières sans Unreal : horloge, incidents, équipage du Dispatch, réserves des zones, nids, végétation, météo, la Veilleuse, raccourcis, faim, armes et munitions, tout en même temps. **Ce sont des parties simulées, pas le jeu.** Les règles et les chiffres viennent du code et des configs. La façon de jouer est supposée (`Tools/Balance/profiles.py`) et reste à recaler sur de vraies parties.

## Lancer

```
python3 Tools/Balance/run_balance.py                      # 7 profils, 40 parties de 5 h chacun (moins d'une minute)
python3 Tools/Balance/run_balance.py --without meteo      # ce qu'un système change vraiment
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

## Mise en place dans l'éditeur

1. `py incidents_content.py` crée les 4 nouveaux incidents (court-circuit, coupure, feu, fuite d'air). `py zero_gravity_setup.py` crée celui de la gravité.
2. `py dispatch_content.py --overwrite` remet les missions et les zones à jour si elles existent déjà. Cela écrase les retouches faites à la main sur ces assets.
3. `creature_nests_content.py` et `planet_weather_setup.py` gardent les assets existants. Si les scripts ont déjà tourné, supprimer d'abord `DA_Nest_Spores`, `DA_Nest_Couvee` et `DA_Incident_WeatherSurge`.

Pour tout retirer : vider `RandomIncidents` dans Project Settings > Ship World suffit à couper les incidents aléatoires.

## Ce que la simulation montre encore

- **Au-delà de 5 heures, rester au poste ne suffit plus.** Sur 9 heures, celui qui sort peu finit sans réserves et avec 5 ou 6 zones englouties. Il n'est pas bloqué, mais il doit aller tuer les cœurs lui-même. Cela correspond au principe « le temps avance et les problèmes s'aggravent », donc ce n'est pas corrigé.
- **La météo change peu le résultat d'une partie.** Elle sert surtout au rythme et à l'ambiance.
- **La réussite des missions tourne autour de 40 %** pour les profils actifs (20 % de réussites partielles en plus), un peu sous l'objectif de 45 %.
- **Le feu ne brûle pas les réserves** : aucun code ne relie `Incident.Fire` aux stocks des zones. Il ne laisse donc pas encore de trace durable.
- **Munitions** (29 décembre) : le joueur part sans arme et ne trouve que ce que les zones contiennent. Il tire de 30 à 100 balles en 5 h et finit la plupart des combats à l'arme de mêlée (`MELEE_DEATH`, supposé). Si c'est trop dur en jeu : augmenter `Resource.Ammo` dans `dispatch_content.py`.
- **Faim du joueur** : à 4 points par heure et 30 points par ration supposés, il mange toutes les 9 minutes environ. À vérifier en jeu avant de toucher à quoi que ce soit.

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

## Limites

Le sabotage, le métro, le télépilotage, les coéquipiers enfermés et les améliorations ne sont pas simulés. Les combats, les trajets à pied et le butin du joueur sont des suppositions. Avec moitié moins ou moitié plus de combats, ou une mortalité doublée, les parties sans issue restent rares (12 % au plus, sur 16 parties par profil, avant le dernier réglage des survivants).
