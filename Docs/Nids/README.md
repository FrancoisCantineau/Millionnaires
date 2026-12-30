# Nids de créatures

Des nids poussent dans le vaisseau. Laissés seuls, ils grossissent, se propagent de zone en zone,
mangent les réserves et rendent les créatures plus agressives. On les détruit en mission (feu,
explosifs, lumière, à la rigueur à l'arme) ou on envoie une équipe du Dispatch les purger.

Tout se retire en désactivant un plugin : `CreatureNests` (le cœur) et sept ponts.

## Ce que fait le jeu

| Quoi | Où | Comment |
|---|---|---|
| Croissance | `CreatureNests` | Graine → en croissance → mature, sur l'horloge du vaisseau (heures fictives). Un nid soigne ses blessures s'il est tranquille. |
| Propagation | `CreatureNests` | Un nid mature essaie toutes les quelques heures de pondre un nouveau nid, dans sa zone ou une zone reliée (`ZoneLinks`, dans `DefaultGame.ini`). 2 nids par zone et 14 en tout au maximum. |
| Nids abstraits | `CreatureNests` | Un nid vit dans sa zone même si aucun niveau n'est chargé. Quand un niveau contenant des **sites** de sa zone se charge, il prend un site libre et devient visible. |
| Pression | `CreatureNests` | Chaque nid pèse sur sa zone selon son stade (couvée mature = 1,2 ; spores matures = 0,7). Les ponts lisent cette pression. |
| Danger et réserves | `CreatureNestsZoneBridge` | Danger de la zone +0,1 par point de pression (max 0,25). Chaque heure, les nids mangent le frais, les conserves et l'eau de leur zone : la chambre froide infestée se vide, l'équipage doit aller plus loin. |
| Dispatch | `CreatureNestsDispatchBridge` | Une équipe dehors là où un nid grossit perd des chances et prend du stress (ligne radio). Une équipe qui revient d'une zone signale ses nids. Une infestation connue assez lourde devient une offre « Purger les nids » ; une purge réussie brûle jusqu'à 2 nids. |
| Créatures | `CreatureNestsCreatureBridge` | Les créatures qui sortent d'un nid vivent dans le territoire autour. Un nid attaqué crie : les créatures à 35 m accourent. Les nids du territoire où se trouve le joueur augmentent l'agressivité. |
| Lumière | `CreatureNestsLightSenseBridge` | Un nid trop éclairé (lampes, torche, fusée) perd de la vie et pousse moins vite. Rallumer une salle ou tenir la torche dessus est une arme. |
| Végétation | `CreatureNestsGrowthBridge` | Les nids poussent jusqu'à 1,4 fois plus vite dans une zone envahie. Leur pression accélère la végétation (+15 % par point, 40 % au plus) et un nid mature apporte des spores dans une zone saine (des taches, pas plus). Une zone engloutie fait éclore un nid. Brûler la zone brûle ses nids. Le chalumeau brûle le nid que touche sa flamme (`TorchDamageScale`). |
| Armes | `CreatureNestsCombatBridge` | Balles et coups : peu efficaces (x0,15 à x0,4). Une arme déclarée `Damage.Kind.Fire` compte aussi comme du feu. Explosions : tous les nids dans le rayon (x2 à x2,5). |
| Incidents | `CreatureNestsShipWorldBridge` | Zone dans le noir (coupure) : les nids poussent 1,6 fois plus vite. Incendie : brûle les nids de la zone chaque heure. On peut laisser brûler exprès. |

Le chalumeau de la végétation (touche T) est le premier feu du joueur. En plus de lui, n'importe quel acteur avec un composant **Creature Nest
Hazard** (type `Nest.Damage.Fire`) brûle les nids autour de lui (lance-flammes, cocktail, flaque de
carburant). Même chose pour une fusée éclairante (`Nest.Damage.Light`) ou une charge (`Burst`).

## Les deux nids de départ

- **Grappe de spores** (`DA_Nest_Spores`) : pousse en 10 h, fragile, déteste la lumière, brûle très bien, se propage vite. Ne libère pas de créature.
- **Couvée** (`DA_Nest_Couvee`) : pousse en 24 h, coriace (balles x0,15), sensible au feu et aux explosifs, laisse sortir un Listener quand le joueur a le dos tourné, en envoie un de plus quand on l'attaque.

Nouvelle partie : une couvée déjà bien avancée dans les gaines techniques, des spores qui démarrent
dans la chambre froide. Personne ne le sait encore.

## À faire dans l'éditeur (une fois le C++ compilé)

1. `py creature_setup.py` si les créatures n'existent pas encore (BP_Creature_Listener).
2. `py creature_nests_content.py` : crée les deux nids.
3. `py dispatch_content.py` : crée la mission de purge `DA_DM_Purge_Nids` (les autres actifs existants ne bougent pas).
4. **Placer les sites à la main** (Place Actors > *Creature Nest Site*) là où un nid a du sens : coin
   sombre d'une gaine, derrière les étagères de la chambre froide, sous un plafond. Remplir `ZoneTag`
   (ou le laisser vide s'il y a un Zone Volume autour). `StartingNest` pour un nid posé dès le départ.
   Le losange `CreatureSpawnOffset` (déplaçable dans la vue) est l'endroit d'où sortent les créatures.
5. Placer un *Creature Territory Volume* autour des sites qui laissent sortir des créatures.
6. Pour le vrai look : un Blueprint enfant de `CreatureNestActor` (mesh, matériau qui pulse,
   événements `OnNestHurt`, `OnNestDestroyed`, `OnCreatureReleased`), à mettre dans `Nest Actor Class`
   du nid. En attendant, c'est une sphère.

## Tester (console)

- `nests.debug 1` : liste à l'écran (zone, stade, croissance, vie, site, vitesse).
- `nests.list` : la même dans le journal, plus la pression par zone.
- `nests.seed Zone.Food.Kitchen DA_Nest_Couvee 1` : pose une couvée mature (connue) dans la cuisine.
- `nests.grow 12` : fait avancer de 12 heures (croissance et propagation).
- `nests.damage Zone.Technical.Ducts 500 Nest.Damage.Fire` : brûle les nids des gaines.
- `nests.reveal` : tous les nids deviennent connus (offres de purge au Dispatch).
- `nests.clear` : plus aucun nid (ceux de départ reviennent, comme une nouvelle partie).

Calibrer la lumière : `lightsense.Debug 1` près d'un nid, puis ajuster `LightHarmLux` dans le nid ou
`LuxScale` du pont (`DefaultGame.ini`). Les seuils actuels sont des estimations.

## Points de design à trancher

- Faut-il afficher les nids connus sur la carte 3D (DeckMap) et sur le tableau de bord ? Pas fait.
- Le lance-flammes : arme de WeaponSystem (avec composant Hazard), ou objet à usage unique ?
- Faut-il qu'un nid soit visible de loin (son, odeur, lueur) pour qu'on le cherche, ou qu'on tombe dessus ?
