# Zone des quartiers de l'équipage : plan de construction

Demande de François (2026-12-06) : une NOUVELLE zone (ne pas reprendre L_QuarterHallway1 / L_QuarterRoom1, seulement leurs assets, kit Galaxy dans `/Game/Galaxy`), grande, sur plusieurs étages, connectée et logique, avec ascenseurs, portes qui s'ouvrent, vivante, un minimum optimisée. Éclairage **sombre et oppressant**, certaines lampes qui vacillent. Toutes les lumières sont des lampes du jeu (ALightBase / LightBaseComponent) branchées sur les incidents : une coupure ou une alerte doit déjà agir sur l'éclairage.

## Règles du kit Galaxy (relevé `Docs/QuartersSurvey`, branche claude/quarters-survey)
- Grille 100 cm. Sol : dessus des dalles à z = 0 (SM_Floor_*_A, 10 cm d'épaisseur, pivot sur un bord). Hauteur d'un pont : **450 cm** de sol à sol ; le plafond d'un pont est le sol du pont du dessus (dalles SM_Floor_4x4_A à z = 450, comme dans L_QuarterHallway1).
- Murs : les Blueprints `BP_Wall_Arrangement_Type_A_*` / `Type_B_*` (Long = 600 cm, Medium = 200, Short = 100, Corner, Ramp), posés à z = 10 sur la ligne du mur, yaw 0 = mur le long de +X, intérieur côté +Y, le sol intérieur commence à +30 cm. Ils montent à ~440 cm avec corniche. Préférer ces arrangements aux meshes en vrac (moins d'acteurs, déjà cohérents).
- Plafond haut : `BP_Ceiling_Arrangement_A/B` (voûte de 550 cm) pour les grands volumes.
- Portes de couloir : SK_Door_A (animée, ~5 m) avec `A_Door_A_Anim`. Portes de cabine : SM_Door_B_Frame_A (400×300) + SM_Door_B_Static (180×220) en battant coulissant. Ascenseur : SM_Elevator + SM_Elevator_Cap, porte palière SK_Elevator_Door_A (`A_Elevator_Door_A_Anim`).
- Escaliers : SM_Stairs_A (208×146×66) empilés ; rampes SM_Floor_Ramp_2x3_A (+100 cm sur 300).
- Vivant : arrangements Living_*, Planter_*, Console_*, Prop_*, arbres et plantes (Natural), écrans (Monitors, Large_Screen), drone BP_SM_Drone_A_Activated, BP_Speaker du jeu pour la musique et les annonces.

## Nouveaux acteurs C++ (plugin ShipWorld)
- `AShipDoor` : s'ouvre quand un pion entre dans Trigger, se ferme après CloseDelay. Animation squelettique (DoorMesh + OpenAnimation, OpenedTime = instant « ouvert » si l'anim fait ouvrir-fermer) ou battant statique (Leaf + LeafOpenOffset). Coupure de courant (Zone/Floor) : Freeze (défaut), ForceClose ou ForceOpen. bStartLocked pour les cabines fermées. Blocker = collision quand fermée.
- `AShipElevator` : Stops (hauteur, nom, porte palière AShipDoor). Un pion qui approche d'une porte palière appelle la cabine. bShuttleMode : debout dans la cabine, on part vers l'arrêt suivant après RideDelay. Coupure : la cabine finit son trajet et reste portes ouvertes ; il faut prendre l'escalier. Les portes palières gardent ZoneType vide (l'ascenseur gère le courant).
- Lampes : ZoneType hiérarchique + Floor ; grésillent (IncidentSputterDuration) avant de s'éteindre ; les lampes d'urgence (config `bIsEmergencyLight`) passent au rouge.
- Console : `ship.powercut Zone.Quarter`, `ship.powercut Zone.Quarter.Deck2`, `ship.powerrestore`, `ship.incidents`.

## Plan (vue de dessus, X vers l'est, Y vers le nord, 1 case = 1 m)

Emprise ~64 × 40 m, 3 ponts (z = 0, 450, 900). Tags : `Zone.Quarter.Hub`, `Zone.Quarter.Deck1..3`, `Zone.Quarter.Stairs`. Floor = 1, 2, 3.

```
            N
   +--------------------------------------------------------------+
   | Aile Ouest (cabines)  |   PUITS CENTRAL (atrium)   | Aile Est (cabines) |
   |  couloir 4 m, 30 m    |   16 x 16 m, vide sur      |  couloir 4 m, 30 m |
   |  6+6 cabines / pont   |   3 ponts, coursives 3 m   |  6+6 cabines / pont|
   |                       |   2 ascenseurs côté nord   |                    |
   +-----------+-----------+-------------+--------------+--------------------+
               | Cage d'escalier de service (sud-ouest), toujours accessible |
               +--------- Sortie sud pont 1 : vers le reste du vaisseau -----+
```

### Puits central (Zone.Quarter.Hub) : la pièce phare
- 16 × 16 m, vide sur les 3 ponts (13,5 m), voûte BP_Ceiling_Arrangement en haut. Coursives de 3 m aux ponts 2 et 3 avec garde-corps (SM_Platform_Railing_*), qui relient les deux ailes.
- Pont 1 = salle commune : réfectoire (tables, chaises), coin salon (Living_A..E), grand écran (Large_Screen_A) qui diffuse, jardinière centrale avec un arbre (SM_Tree_C/D, Planter_D) : le cœur « vivant » des quartiers.
- 2 ascenseurs (AShipElevator, 3 arrêts : Pont 1/2/3) dans une cage côté nord, portes palières sur chaque coursive.
- Lumière : quelques douches de lumière étroites depuis la voûte, l'écran, la jardinière ; tout le reste dans la pénombre.

### Ailes de cabines (Zone.Quarter.Deck1..3, est et ouest)
- Couloir 4 m de large, 30 m de long, cabines des deux côtés (6 par côté), cabine 4 × 5 m, porte AShipDoor à battant (Door_B).
- Numérotation sur les portes (SM_Number_*) : 1xx pont 1, 2xx pont 2, 3xx pont 3.
- 1 cabine sur 4 ouverte et habitée (lampe chaude, écran allumé, désordre : Paper_Stack, Cup, Cushion, Crate ouverte) ; les autres verrouillées (bStartLocked). Une cabine pillée et sombre par aile.
- Pont 1 : à la place de 4 cabines, une buanderie / salle technique (Wall_Pipes, Tech, Console) et l'infirmerie de pont (vide, Medical à venir).
- Pont 3 ouest : salon d'observation au bout de l'aile, grandes vitres (Large_Glass_A_45, Exterior_Shell_Window) sur l'espace (SM_Planet, SM_Moon au loin).
- Bout de l'aile est pont 3 : porte de maintenance verrouillée (raccourci futur).

### Cage d'escalier de service (Zone.Quarter.Stairs)
- Sud-ouest du puits, 6 × 8 m, volée en deux demi-paliers par pont, porte AShipDoor à chaque pont (PowerCutBehavior = ForceOpen : on peut toujours fuir par là).
- Éclairage : uniquement des lampes d'urgence (BP_QuarterEmergencyLight), rouge faible, une qui vacille.

### Sortie
- Pont 1 sud : grande porte SK_Door_A vers le reste du vaisseau (sas), PowerCutBehavior = Freeze.

## Éclairage : sombre et oppressant
- PostProcessVolume global : exposition FIXE (pas d'auto-exposure), réglée pour que le noir reste noir ; vignette, grain léger, bloom bas. ExponentialHeightFog volumétrique très faible pour voir les faisceaux. SkyLight absente ou à ~0.
- Lumière principale = BP_QuarterCorridorLight (spot SM_Light_F) tous les 6 à 8 m dans les couloirs, en quinconce, avec de vraies zones d'ombre entre deux ; intensité basse, 3000–4000 K ; ombres seulement 1 lampe sur 3 ; rayon d'atténuation serré.
- ~15 % des lampes sur `DA_LightFlickering` (au moins une par couloir, jamais deux voisines) ; une ou deux qui grésillent fort près de l'escalier.
- Lampes d'urgence (rouge) éteintes en temps normal, qui s'allument à la coupure : sorties, escalier, ascenseurs.
- Toutes les lampes : ZoneType = sous-zone du pont, Floor = numéro de pont. Aucune lumière « nue » (PointLight/SpotLight seule) : seulement des acteurs lampes.
- Vérifier par captures, en normal puis après `ship.powercut Zone.Quarter` et `ship.powercut Zone.Quarter.Deck2`.

## Organisation et optimisation
- Niveau `/Game/Millionnaires/Maps/Quarters/L_Quarters` (persistant : lumière globale, PPV, fog, PlayerStart, GameMode) + un Level Instance par morceau (`LI_Quarters_Hub`, `LI_Quarters_Deck1..3`, `LI_Quarters_Stairs`) pour pouvoir les brancher plus tard dans la grande carte du vaisseau.
- Cabine type construite une fois puis réutilisée en Packed Level Actor (ISM) ; tous les props répétés en instances.
- Cull distance sur les petits props, lampes en Movable (Lumen), pas de lumière statique.
