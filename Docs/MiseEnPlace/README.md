# De la compilation à la première partie

Le seul ordre à suivre pour jouer dans `L_TestProcedural1`. Les étapes 0 et 1 suffisent pour jouer la boucle :
salle de commandes, panne, réparation, retour. Les étapes 2 à 9 ajoutent le reste, dans l'ordre où il apporte le plus.
On peut s'arrêter après n'importe laquelle : ce qui n'est pas posé ne gêne rien.

**Rien n'a encore été compilé ni joué.** Ce guide vient de la lecture du code. Si un geste ne marche pas comme écrit ici,
c'est le guide ou le code qui a tort.

Deux outils font le tri, plus les tests automatiques de l'étape 0. Dans la console de l'éditeur (Output Log, champ du bas) ou dans le menu **Millionnaires** en haut
de la fenêtre :

| Outil | Ce qu'il fait |
|---|---|
| `py setup_game.py` | Crée tout le contenu (missions, équipage, sons, composants du joueur), dans le bon ordre. Ne touche à aucun niveau |
| `py check_level.py` | Lit le niveau ouvert, et dit ce qui manque ou est mal réglé, avec le geste à faire. Ne pose rien |

---

## 0. Compiler et créer le contenu

1. Fermer l'éditeur, récupérer la branche. Clic droit sur `Millionnaires.uproject` > *Generate Visual Studio project files*,
   puis compiler en *Development Editor*. Une erreur : la copier telle quelle à Claude. Ou lui dire « compile », il s'en charge.
   Les endroits où une erreur est la plus probable : [premiere-compilation.md](premiere-compilation.md).
2. Ouvrir l'éditeur. Fermer les fenêtres de Blueprint ouvertes, surtout celle du joueur.
3. `py setup_game.py`. Une fenêtre montre l'avancée. À la fin, le bilan dit quels scripts ont un problème, et la
   commande pour ne relancer que ceux-là. Rapport : `Saved/MiseEnPlace/contenu.txt`.
4. **Lancer les tests automatiques.** Fermer l'éditeur, puis double-clic sur `Tools\GameTests\lancer_tests.bat`. Unreal tourne sans fenêtre et
   vérifie les systèmes un par un, puis la boucle entière. Lire la première ligne du résultat, voir ci-dessous.
5. Conseillé avant de toucher au vrai niveau : `py tg_build.py`, puis Play dans `L_TestGallery`. Les baies **Mission et retour** et
   **Missions qui s'enchaînent** disent si la boucle marche, sans rien poser. Si elle ne marche pas là, elle ne marchera pas ailleurs.

**Lire le résultat des tests** (gardé dans `Saved/TestsAuto/rapport.txt`) :

| Première ligne | Quoi faire |
|---|---|
| `TOUT EST BON` | Passer à la suite |
| `44 tests : 41 réussis, 3 en échec` | Le jeu se lance quand même. Sous chaque `ÉCHEC`, la phrase en anglais après `>` dit ce qui n'est pas arrivé. Envoyer le rapport à Claude |
| `AUCUN TEST N'A TOURNÉ` ou `LES TESTS N'ONT PAS PU TOURNER` | La raison est écrite juste après : pas compilé, module manquant, Unreal introuvable |

« La même erreur dans plusieurs tests » se corrige d'abord : c'est souvent une seule cause. Si « Le petit monde des tests marche » échoue, c'est
le banc d'essai qui est en faute, pas le jeu. Ces tests n'ouvrent aucun niveau et ne touchent pas aux sauvegardes du joueur. Ils ne disent rien de ce
qui se voit, s'entend ou se pose à la main : `check_level.py` et une vraie partie restent nécessaires. Détails : [Tools/GameTests](../../Tools/GameTests/README.md).

Si des contenus existaient avant la traduction anglaise : une fois, `py setup_game.py --overwrite --force` (perd les réglages faits à la main dans ces contenus), sinon ils restent en français dans
les deux langues ([Localisation](../Localisation/README.md)).

Après chaque mise à jour du code : refaire les points 3 et 4. Ce qui existe déjà est gardé, avec les réglages faits à la main.
Pour refaire un contenu précis, par exemple `py setup_game.py --overwrite --only missions_content` : ses réglages à la main sont perdus.

---

## 1. La boucle minimum

**Cinq choses à poser.** Ouvrir `/Game/40-Levels/Testing/L_TestProcedural1` (l'éditeur démarre sur `L_Weapons`).
Choisir deux pièces, à une ou deux minutes de marche l'une de l'autre : la *salle de commandes* et la *sous-station B*. Des pièces provisoires
suffisent, tout se déplace ensuite. Les acteurs se trouvent dans *Place Actors*, en tapant leur nom.

| | Poser | Où | Réglages |
|---|---|---|---|
| 1 | `Mission Area Volume` | Salle de commandes | Agrandir `Box` à toute la pièce. Area Tag `Area.ControlRoom` |
| 2 | `Player Start` (celui du niveau) | Dans ce volume | Le déplacer. N'en garder qu'un |
| 3 | `BP_Terminal` | Salle de commandes | Definition `DA_Terminal_ControlRoom`, Terminal Id `ControlRoom`, **Needs Power décoché**. Un mesh sur `Body`, puis `ScreenWidget` sur l'écran et `CameraViewPoint` en face |
| 4 | `Repair Point` | Sous-station B | Un mesh (armoire électrique). Composant `Repair` : Repair Tag `Objective.SubstationB.Relay`, Problem Tag `Incident.Power`, Zone `Zone.Technical.Substation`, Repair Prompt « Réarmer le relais » |
| 5 | Composant `Mission Objective` | Sur ce Repair Point (bouton *Add*) | Objective Tag `Objective.SubstationB.Relay` |

Puis trois réglages :

- **Lampes de la sous-station** : les sélectionner, Zone Type `Zone.Technical.Substation`. Sinon la panne ne se voit pas.
  Pareil dans la salle de commandes avec `Zone.Command.ControlRoom`, pour la coupure du tutoriel.
- **Aucun panneau électrique** (`Ship Power Panel`) ne doit avoir `Zone.Technical` ou `Zone.Technical.Substation` dans ses Zones : il réparerait
  la panne en une seconde.
- **Is Spatially Loaded décoché** (Détails > World Partition) sur ces quatre acteurs. `py check_level.py --fix-streaming` le fait pour
  tous. Voir l'encadré.

> **Le piège de ce niveau.** `L_TestProcedural1` décharge ce qui est loin du joueur. Un relais déchargé n'existe plus pour le jeu : sa mission
> n'arrive jamais, et seule une ligne « not offered » de l'Output Log le dit. Tout ce que le jeu cherche de loin doit rester chargé : points de réparation, volumes de
> zone et de mission, lits, relève, sites de nids et de sabotage, interphones, météo. Le vérificateur les surveille. Ne pas
> les attacher à un autre acteur, qui les entraînerait avec lui.

**Vérifier** : `py check_level.py`. Quand il dit « Tout ce qu'il faut pour la première boucle est posé », sauver et jouer.

**Ce qui doit se passer.** MERIDIAN parle, la salle de commandes s'éteint 45 secondes, Mara appelle, puis la sous-station B tombe
en panne et la mission est au tableau de bord, une à deux minutes après le réveil. Sortir, aller au relais, interagir une fois et rester à côté 20 secondes, revenir : la prime tombe.

Sans attendre le tutoriel : `onboarding.skip`, ou « Passer l'introduction » dans les options. La panne tombe tout de suite. S'il est déjà fini :
`ship.powercut Zone.Technical.Substation`.

| Ça ne marche pas | Regarder |
|---|---|
| Pas de mission au tableau | `campaign.status` (« NOT IN THIS LEVEL »), puis `py check_level.py` : relais mal réglé ou déchargé |
| La mission part comme si on était déjà dehors | Le Player Start n'est pas dans le Mission Area Volume |
| Le relais ne propose rien | Il n'est pas en panne : Problem Tag ou Zone différents de la panne (`ship.incidents`) |
| Mission réussie, pas d'argent | `py setup_game.py --only sabotage_content` (les crédits) |

---

## 2. Mourir et être relevé

- Un `Recovery Point` par lit d'infirmerie : le joueur s'y réveille, et un corps ramené y est sauvé.
- Un `Crew Relay Start` à la porte de la salle de commandes, flèche vers l'intérieur : c'est là qu'arrive l'équipier suivant.

Essayer : pendant la mission, `test.damage 200`. Détails : `Docs/Releve`.

## 3. Délimiter les zones

Un `Zone Volume` par zone visitée, avec son Zone Tag. Commencer par `Zone.Command.ControlRoom`, `Zone.Technical.Substation`
et les zones entre les deux. C'est lui qui dit au jeu où est le joueur : sorties « J'y vais moi-même » du Dispatch, réserves des
casiers, créatures, carte.

## 4. Les missions qui s'enchaînent

Une mission arrive seulement si **tous** ses points de réparation sont posés. On peut donc les ajouter une par une. **Ventilation** d'abord : sa
zone, le pont technique des quartiers, existe déjà.

Pour chaque ligne : un `Repair Point` par tag, le même tag dans Repair Tag et dans l'Objective Tag d'un composant `Mission Objective`,
la Zone de la ligne, et **Problem Tag vide**. Le reste vient de la recette.

| Mission | Zone | Tags (`Objective.`…) |
|---|---|---|
| Ventilation | `Zone.Quarter.Tech` | `Ventilation.DamperA`, `DamperB`, `DamperC` |
| Feu en cuisine | `Zone.Food.Kitchen` | `KitchenFire.Gas`, `SprinklerA`, `SprinklerB` |
| Chambre froide | `Zone.Food.ColdStorage` | `ColdStorage.Purge`, `Compressor` |
| Pompes des serres | `Zone.Food.Hydroponics` | `Hydroponics.ValveA`, `ValveB`, `ValveC` |
| Fissures dans la soute | `Zone.Cargo` | `CargoHull.PlateA`, `PlateB` |
| Moteur auxiliaire | `Zone.Engine` | `Engine.Isolate`, `InjectorA`, `InjectorB`, `StarterA`, `StarterB` |
| *Suie dans les gaines* | `Zone.Technical.Ducts` | `Smoke.FilterA`, `FilterB` |
| *Congélateur de secours* | `Zone.Cargo` | `Freezer.Start` |
| *Condenseurs* | `Zone.Engine` | `Condensers.A`, `B` |

En italique : elles suivent une mission perdue (cuisine, chambre froide, serres). Les poser après celle qui les cause.

Vérifier : `py check_level.py --step 4`. Essayer : `campaign.status`, `campaign.open <mission>`. Détails : `Docs/BoucleJouable`.

## 5. Les raccourcis

Commencer par la porte de service de la base (`Shortcut.Base.ServiceDoor`), la plus utile : un `Shortcut Door`, flèche rouge vers le
côté d'où elle s'ouvre, un mesh sur `Leaf` et sur `Bar`. Les 13 autres et leurs réglages : `Docs/Raccourcis`. Vérifier : `--step 5`.

## 6. Équiper la salle de commandes

Chacun a besoin d'un mesh, sinon il est invisible.

| Poser | Sert à | Réglage |
|---|---|---|
| `BP_ShipScreen` | Carte du vaisseau | |
| `Dispatch Armory Rack` | Confier une arme à l'équipage | |
| `Dispatch Supply Locker` | Reprendre des munitions | Item `DA_Ammo_Pistol` |
| Un second `Dispatch Supply Locker` | Se soigner avec les trousses que l'équipage rapporte | Item `DA_Item_Medkit`, Count Per Use 1 |
| `Service Dispenser`, à l'infirmerie | Se soigner : rien ne guérit tout seul dans ce jeu | Profile `DA_Service_Pharmacy`, dans le volume de `Zone.Medbay` (elle prend ses médicaments là) |
| `Upgrade Workbench` | Améliorer lampe, armes, combinaison | |
| `Intercom Station` | Appels de l'équipage, et de la Mimique | Is Console, et ses `Intercom Button` (`Docs/Equipage`) |
| Composants `Onboarding Anchor` | Ce que le tutoriel fait clignoter (il marche sans) | Anchor Tag, et une petite lampe avec le Component Tag `OnboardingHighlight` (`Docs/Onboarding`) |

## 7. Casiers, créatures, cachettes, végétation, serre

1. **Casiers** : des Blueprints enfants de `Loot Container`, avec leurs meshes, dans chaque zone visitée. Use Zone Distribution coché : le contenu
   vient des réserves de la zone.
2. **Créatures** : un `Nav Mesh Bounds Volume` sur toute la zone jouable (touche P pour voir le sol navigable), un
   `Creature Territory Volume` par zone, puis des `BP_Creature_*` avec ce territoire. Jamais dans la salle de commandes. La Veilleuse vient seule.
3. **Nids** : des `Creature Nest Site` dans les coins sombres (`Docs/Nids`).
4. **Végétation** : `BP_GrowthHeart` dans les gaines (Heart Id `Heart.Ducts`), puis `BP_GrowthObstruction` dans des portes et `BP_GrowthBreach` sur des
   panneaux, avec la zone en tag d'acteur (`Docs/Vegetation`).
5. **Serre** : dans `Zone.Food.Hydroponics`, un `Hydroponic Control Panel` et six `Hydroponic Bed`, Bed Index de 0 à 5, avec leurs meshes
   (`Docs/Vivres`). Sans eux, l'équipage peut quand même s'en occuper depuis le Dispatch.
6. **Discrétion** : deux ou trois `Hiding Spot` par zone où rôde une créature, quelques `Throwable Prop` à portée, et des
   `Noise Surface Volume` sur les caillebotis (`Docs/Discretion`).

## 8. Gravité et météo

- Un `Zero Gravity Volume` autour des salles (Area Tag = la zone) et un `Gravity Generator Panel` pour la rétablir (`Docs/Gravite`).
- Météo de Saturne : niveau ouvert, `py planet_weather_setup.py --place`, puis sauver. C'est la seule commande qui pose un acteur, et un seul (`Docs/Meteo`).

## 9. Survivants, histoire, automates, métro

| Système | À poser | Doc |
|---|---|---|
| Sabotage | `Sabotage Site`, `Sabotage Evidence Board`, six `Sabotage Suspect Card` | `Docs/Sabotage` |
| Histoire du vaisseau | 19 `Story Document` et cinq terminaux, une question à la fois | `Docs/Histoire` |
| Fin de la partie | Un sixième terminal, la balise de secours, aux machines | `Docs/Fin` |
| Survivants barricadés | Un PNJ avec un `Survivor Component`, un `Survivor Intercom` à sa porte | `Docs/Sabotage` |
| Équipiers à secourir | `Crew Rescue Director`, `Crew Rescue Site`, le tag d'acteur `Crew.RallyPoint` | `Docs/Ambiance` |
| Moments d'équipage | `Crew Moment Spot` | `Docs/Equipage` |
| Automates, distributeurs | `Service Automaton`, `Service Dispenser` | `Docs/Automates` |
| Magasin | `Shop Kiosk` avec son Catalog | `Docs/Ambiance` |
| Drone araignée | `BP_RemoteTerminal`, `BP_SpiderDrone` | `Docs/Telepilotage` |
| Métro en réseau | Line Id `l1` sur la ligne déjà posée, Station Id sur ses gares (`g_cen` pour la centrale) | `Docs/ShipMap` |

---

## Les outils en détail

**`py setup_game.py`** : `--list` (l'ordre), `--dry` (dire sans faire), `--from <script>`, `--only <script> ...`, `--gallery` (reconstruit
aussi la galerie), `--overwrite`. L'ordre est écrit à un seul endroit, `Content/Python/game_setup/order.py` : un nouveau script de contenu s'y ajoute.

**`py check_level.py`** : sans option, ce qui bloque la première boucle et tous les acteurs mal réglés. `--step 4 5` montre ces étapes
en détail, `--all` tout, `--select` sélectionne les acteurs à corriger (`--select 3` : celui du point 3). `--fix-streaming` décoche
Is Spatially Loaded là où il le faut : c'est la seule chose qu'il change, Ctrl+Z l'annule. Rapport : `Saved/MiseEnPlace/niveau.txt`.
Les règles sont dans `Content/Python/game_setup/rules.py`, une fonction par sujet.

Il charge tous les acteurs du niveau pour les lire. Il ne juge ni le trajet, ni la lumière, ni la beauté : il faut marcher dedans.

**Le menu Millionnaires** est ajouté par `Content/Python/init_unreal.py`. Supprimer ce fichier le retire, les commandes restent.
