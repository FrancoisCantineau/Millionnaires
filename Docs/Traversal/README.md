# Traversal FPS (plugin TraversalMoves)

Se hisser, enjamber, s'agripper aux rebords, échelles libres, glissade, ramper, tolérance au saut, roulade et chutes. Tout est lu dans la géométrie du niveau : **aucune animation n'est nécessaire** et rien n'est à poser, sauf les échelles. Plugin réutilisable dans un autre jeu (il ne dépend que de GameplayCore). L'ancien plugin TraversalSystem (échelles à montages, conduits, contextes) reste en place.

## Ce que vit le joueur

- **Se hisser** : Saut face à un rebord entre le genou et la tête (50 à 190 cm) : on monte dessus en 0,5 à 1 s. En l'air, avancer vers un rebord à hauteur de poitrine suffit. S'il n'y a pas la place debout dessus (sous des tuyaux, une bouche de conduit), on arrive **accroupi**, puis on se relève dès qu'il y a la place.
- **Enjamber** : en courant (ou en sprint) vers un obstacle fin jusqu'à la hanche (115 cm, 1 m d'épaisseur au plus) avec du sol derrière : on passe par-dessus d'un seul mouvement et on garde de l'élan.
- **S'agripper** : en sautant vers un rebord hors de portée (jusqu'aux mains levées), on s'y accroche. Gauche / droite : on se déplace le long. Relâcher puis avancer, ou Saut : on monte (ou on passe la rambarde). Reculer ou Accroupi : on lâche. **Saut en regardant dans l'autre sens** : on se propulse en arrière, vers la passerelle d'en face. Option : la prise lâche après un temps (`HangMaxTime`), avec un signal 2 s avant.
- **Échelles** : on avance face aux barreaux et on grimpe. Regarder franchement vers le bas en avançant, ou reculer : on descend. **Accroupi maintenu** : on glisse le long des montants. Saut : on se repousse en arrière. En haut, on monte sur le palier (ou on enjambe sa rambarde). En bas, on pose le pied. Depuis l'étage, avancer dans le trou face au vide : on attrape l'échelle.
- **Glissade** : Accroupi en courant vite (au-dessus de 450 cm/s, donc en sprint) : on glisse, plus vite en descente, freiné en montée, un peu dirigeable. Saut pendant la glissade : on saute en gardant la vitesse. Relâcher Accroupi : on se relève.
- **Ramper** : touche Ramper (X) : à plat ventre, très bas (passer sous un lit, une conduite, se cacher). Accroupi : on remonte accroupi. Ramper, Saut ou Sprint : on se relève, s'il y a la place.
- **Tolérance au saut** : on peut encore sauter 0,15 s après avoir quitté un bord, et un Saut appuyé 0,15 s avant d'atterrir part à l'atterrissage.
- **Chutes** : au-delà de 9 m/s (environ 4 m), chute dure : bruit, événement, dégâts (pont Combat). Accroupi juste avant l'impact : **roulade**, 40 % de moins.
- **Bruit** : chaque mouvement s'entend des créatures (échelle : un « clang » par barreau, plus fort en glissant ; glissade ; chute).

## Choix de conception

- **Pas d'animation requise** : la caméra suit le corps, le corps suit un trajet vérifié (balayages de capsule) avant de partir. Si quelque chose bloque, le mouvement ne démarre pas, et l'on ne traverse jamais un mur.
- **Lisible et sûr** : un mouvement ne démarre que si la place est là (debout, sinon accroupi). Rien ne se déclenche en tombant le long d'un mur sans rebord, ni en montant dans un saut (seulement vers le haut de la courbe).
- **Le niveau garde la main** : *Traversal Rule Volume* interdit des mouvements dans une zone (pas d'escalade dans la salle du réacteur pour éviter un raccourci) ; le tag d'acteur `NoMantle` ou `NoLedgeHang` sur un mesh le rend impossible à escalader ou à saisir.
- **Les autres systèmes peuvent dire non** : un « portail d'action » (IActionGateInterface) bloque le départ d'un mouvement (`Traversal.Move.*`) ; un filtre d'un autre plugin peut aussi arrêter un mouvement en cours (gravité perdue sur une échelle).
- **Mains occupées** : pendant l'escalade, l'échelle et l'agrippement, les actions listées dans *Blocked Actions While Climbing* sont refusées aux plugins qui demandent (à remplir quand les armes demanderont).

## Ponts (désactivables un par un)

| Pont | Effet |
|---|---|
| TraversalMovesPassagesBridge | Dans un conduit (Passages), pas d'escalade, d'échelle ni de glissade (une glissade qui y entre s'arrête). On ne peut ni se mettre à plat ventre ni se relever dedans. Entrer à plat ventre dans un conduit marche. |
| TraversalMovesZeroGravityBridge | Sans gravité, aucun de ces mouvements : les commandes de flottaison prennent la main. Perdre la gravité sur une échelle ou accroché à un rebord fait lâcher. |
| TraversalMovesCreatureBridge | États `Creature.State.PreyClimbing` et `PreyProne` sur le cerveau des créatures qui chassent le joueur. Comportement **Ambush Climber** : la créature court là où l'escalade finit (haut de l'échelle, bord du rebord) et attend, face au joueur. |
| TraversalMovesCombatBridge | Les chutes dures font mal (réglages dans `DefaultGame.ini`). |

## Mise en place dans l'éditeur

1. Compiler, puis `py traversal_moves_setup.py` dans la console : composant *Traversal Moves* sur BP_MillionnairePlayerBase, action IA_Prone sur X (IMC_Default) liée à `Action.Prone`.
2. Vérifier que Accroupi et Sprint envoient bien Started **et** Completed (fait par `apply_retouches.py`).
3. **Échelles** : *Place Actors* > « Traversal Ladder Volume » sur chaque échelle. Les barreaux sur la face **arrière** de la boîte, la flèche vers le grimpeur, la boîte du sol jusqu'à environ 1 m au-dessus du palier. Mettre le mesh de l'échelle dans *Pass Through Actors* (sinon ses montants qui dépassent du palier bloquent la sortie).
4. Pour une échelle qui finit sous une trappe : décocher *Top Exit*.
5. Débogage : `traversal.Debug 1` dessine les traces (mur en orange, dessus en jaune, capsules vertes ou rouges, trajet en magenta).

## Réglages utiles (sur le composant)

- Hauteurs : *Mantle Max Height* 190, *Air Mantle Max Height* 125, *Vault Max Height* 115, *Hang Reach Above* 45.
- Durées : *Mantle Duration* 0,5 s (hanche) à *Mantle High Duration* 0,95 s (tête), *Vault Duration* 0,55 s.
- Tension : *Hang Max Time* (0 = sans limite), *Ladder Climb Speed* 170, *Slide Friction*.
- Ramper : *Prone Half Height* 38 (jamais sous le rayon de la capsule), *Prone Mesh Drop* 45 (en attendant des animations de reptation, baisse le corps et la caméra).

## Ce qui manque

- Sons (barreaux, prise, glissade, roulade) : emplacements prêts sur le composant et l'échelle.
- Animations : facultatives, le jeu marche sans. Un balancement de caméra pendant l'escalade serait un bon plus (CameraFeel peut écouter `Event.Traversal.*`).
- IA qui utilise les échelles (liens de navigation) : pas encore.
