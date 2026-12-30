# Les raccourcis du vaisseau

Le vaisseau s'ouvre petit à petit : on va loin par le long chemin, on ouvre un passage là-bas, et on rentre plus
vite. Un raccourci ouvert le reste, et c'est sauvegardé. Rien n'est posé par script : ce qui suit dit quoi placer.

## Ce que vit le joueur

1. **Il le repère.** Passer à moins de 5 m en le regardant, ou essayer de l'ouvrir du mauvais côté. À partir de là
   il est sur la carte (une croix orange, avec la façon de l'ouvrir) et sur le terminal, page « Raccourcis ».
   Une équipe revenue d'une expédition réussie peut aussi en signaler un.
2. **Il l'ouvre**, avec du temps et du bruit que les créatures entendent :

| Sorte | Comment |
|---|---|
| Porte barrée | La barre se lève d'un seul côté. De l'autre, l'invite dit que c'est barré |
| Échelle repliée | Se décroche d'en haut. Elle tombe avec fracas |
| Débris dans un conduit | Un morceau à la fois, des deux côtés. Ce qui est dégagé le reste, même si on abandonne |
| Trappe ou grille | Comme avant (Passages) : dévisser, ou défoncer de l'intérieur |
| Ascenseur hors service | Refaire son relais, avec des pièces. Pas de bricolage possible |

3. **Tout le vaisseau en tient compte.** L'itinéraire de la carte passe par là, dans les deux sens. Le tableau de
   bord dit si une mission est tout près, à quelques ponts ou à l'autre bout, et quel raccourci connu aiderait.
   Les équipes du Dispatch mettent moins de temps et le disent à la radio.
4. **Il peut redevenir impraticable** : un ascenseur sans courant ou coincé, une cloison scellée. La carte et les
   équipes refont le grand tour tant que ça dure.

## Les 14 raccourcis prévus

Le lien est celui du plan (`Docs/ShipMap`). Les minutes sont celles du trajet depuis la salle de commandes, pour
une équipe : elles ne sont jamais montrées au joueur.

| Tag (`Shortcut.`…) | S'ouvre depuis | Mène à | Quoi poser | Lien |
|---|---|---|---|---|
| `Base.ServiceDoor` | Gaines techniques | Salle de commandes | Porte | l134 |
| `Service.SubstationDuct` | Sous-station B ou gaines | L'autre côté | Débris | l135 |
| `Service.KitchenDuct` | Cuisines ou gaines | L'autre côté | Débris | l136 |
| `Service.StageDuct` | Gaines ou atrium | L'autre côté | Débris | l137 |
| `Service.CargoDuct` | Soute ou gaines | L'autre côté | Débris | l138 |
| `Technical.NozzleGallery` | Machines | Sous-station B | Porte | l133 |
| `Engine.FreightElevator` | Machines | Rotonde | Ascenseur et relais | l124 |
| `Cargo.CoolantDuct` | Soute ou machines | L'autre côté (joueur seul) | Débris | l131 |
| `Suites.DropLadder` | Suites | Atrium | Échelle | aucun |
| `Quarters.GardenHatch` | Pont technique des quartiers | Jardin | Trappe (Passages) | l11 |
| `Quarters.KitchenHatch` | Pont technique des quartiers | Cuisine | Trappe (Passages) | l25 |
| `Quarters.InfirmaryBackDoor` | Infirmerie | QuarterRoom1 | Porte | l33 |
| `Quarters.LaundryDoor` | Laverie | Escalier | Porte | l51 |
| `Quarters.GreenhouseLadder` | Serre | Suites de l'équipage | Échelle | l61 |

Le plus rentable est la porte de service de la base : les gaines passent de 7 à 3 minutes, la sous-station B de 10
à 8. Avec le monte-charge, les machines passent de 16 à 3.

## Mise en place

Tout le contenu d'un coup, dans le bon ordre : `py setup_game.py` (`Docs/MiseEnPlace/README.md`). `py check_level.py --step 5` dit ensuite
quels raccourcis manquent ou sont mal réglés. Pour ne refaire que cette partie :

1. `py upgrades_content.py` s'il n'a pas été lancé (les pièces), puis `py shortcuts_content.py`.
2. `py missions_content.py --overwrite` pour la page « Raccourcis » du terminal. **Cela efface les retouches faites à
   la main** sur les missions et le terminal qu'il crée.
3. `py sounds_setup.py --overwrite` pour les sons provisoires.
4. Essayer dans la baie « Raccourcis à ouvrir » de `L_TestGallery` (`py tg_build.py`).

À poser **à la main**, un raccourci à la fois. Ceux qui ne sont pas posés ne gênent rien :

- **Porte** : `Shortcut Door`, la flèche rouge vers le côté d'où elle s'ouvre. Meshes `Leaf` et `Bar` en position
  fermée, puis `Leaf Rotation` (pivot sur les gonds) ou `Leaf Offset` (coulissante). Régler la taille de `Blocker` et
  de `Handle`. Pour une porte du vaisseau déjà en place : laisser `Leaf` vide, décocher `Use Blocker`, et mettre
  cette porte dans `Linked Actors` du composant Shortcut.
- **Échelle** : `Shortcut Ladder` au bord de l'étage du haut, mesh relevé, `Drop Offset` = la descente. Poser un
  `Traversal Ladder Volume` là où elle sera une fois en bas, et le mettre dans `Linked Actors`.
- **Débris** : habiller le passage avec des meshes ordinaires, poser un `Shortcut Debris` au milieu et lister ces
  meshes dans `Pieces`, dans l'ordre où ils partent. Un morceau = 3 secondes de travail (`Work Seconds` de `Handle`).
  `Handle` doit dépasser un peu des débris. Le volume pour ramper reste comme d'habitude.
- **Trappe** : le `Passage Hatch` habituel, avec le tag dans `Link Tag` et le lien du plan dans `Passage Id`.
- **Ascenseur** : `Passage Elevator` avec le tag dans `Link Tag` et `l124` dans `Passage Id`. En bas, un `Repair Point`
  dont le `Repair Tag` est ce même tag (le reste vient de la recette). Ajouter sur ce Repair Point un composant
  Shortcut avec le tag et `Opens From` sur `Any` : le joueur le repère alors en passant, et la carte montre
  l'endroit exact du relais.

Dans tous les cas, mettre le tag dans `Shortcut Tag` du composant Shortcut. Deux acteurs avec le même tag (les deux
bouts d'un conduit) s'ouvrent ensemble.

## Changer ou ajouter

Les tableaux sont en haut de `Content/Python/shortcuts_content.py`. Ajouter le tag dans `Config/Tags/Shortcuts.ini`,
lancer `python3 Tools/CodeChecks/check_shortcuts.py . -v` (il montre le gain de chaque raccourci), puis le script avec
`--overwrite`.

Une récompense de mission ou une végétation qui perce une cloison ouvrent aussi un raccourci, comme avant.

Console : `shortcut.list`, `shortcut.open <tag|all>`, `shortcut.spot <tag|all>`, `shortcut.block <tag>`,
`shortcut.unblock <tag>`, `shortcut.way [zone]`, `shortcut.reset`.

## Retirer une partie

| Désactiver | Ce qui disparaît |
|---|---|
| `DeckMapShortcutsBridge` | Croix sur la carte et itinéraires |
| `DispatchShortcutsBridge` | Équipes plus rapides, signalements |
| `TerminalsShortcutsBridge` | Liste du terminal (la page reste vide) |
| `ShortcutsMissionBridge` | Lignes « trajet » du tableau de bord |
| `ShortcutsDialogueBridge` | Répliques à l'ouverture |
| `PlayerHUDShortcutsBridge` | Barre de progression à l'écran |
| `RepairPointsShortcutsBridge` | Relais qui ouvrent un raccourci |
| `TraversalMovesShortcutsBridge` | Échelle impossible à grimper avant sa chute |
| `PassagesShortcutsBridge` | Lien avec trappes, vide-ordures et ascenseurs |

Pour retirer `ShipShortcuts`, désactiver aussi tous les ponts dont le nom contient `Shortcuts`.
