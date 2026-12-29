# Discrétion : le bruit et l'ombre

Le joueur fait du bruit, les créatures l'entendent, et il a de quoi en jouer. Rien n'a encore été compilé, joué ni écouté : tous les
chiffres sont des paris.

## Ce que le joueur peut faire

| Geste | Touche | Ce que ça donne |
|---|---|---|
| Marcher accroupi | Ctrl | Pas quatre fois moins bruyants, moins visible. |
| Pousser une porte doucement | l'approcher ou l'ouvrir accroupi | Elle s'ouvre lentement et presque sans bruit. |
| Se cacher | E devant un casier, un lit | Vue étroite vers l'extérieur. E ou saut pour sortir. |
| Retenir son souffle | A, maintenir | Plus rien ne sort de la cachette, 9 s au plus, moins après une course. Trop longtemps : une grande inspiration bruyante. |
| Lancer un objet | C | Ce qui écoute va voir où il tombe. Trois objets au plus. Une bouteille se brise, une boîte se ramasse. |
| Éteindre la lampe | F | Dans le noir, les créatures sentent le joueur de bien moins loin. |
| Tamiser la lampe | W | Un quart de la lumière, moitié moins loin, batterie qui dure plus de deux fois plus. |
| Tourner la dynamo | B, maintenir | Remonte la batterie jusqu'à 25 %, avec un bruit de cliquet. |

Les touches se changent dans le menu pause.

## Le dilemme de la lampe

- Contre le **Figé**, il faut de la lumière, et assez : tamisée, elle risque de ne plus l'arrêter.
- Contre la **Veilleuse**, il ne faut plus de lumière du tout. Tamisée, elle la remarque de moins loin.
- Contre l'**Écouteur**, la lampe ne compte pas, mais la dynamo l'appelle.

Donc aucune position de la lampe n'est bonne partout, et la recharger quand elle est vide coûte du bruit.

## Ce que les créatures en font

- **Entendre.** Pas, courses, chutes, portes, armes, réparations, trappes, terminaux, dynamo, radio dans l'oreillette, ventre vide.
  Un mur divise le bruit par deux, un autre pont encore plus.
- **Le ronron des machines** couvre les petits bruits, plus fort dans la salle des machines que chez les passagers. Une coupure
  de courant rend le noir au joueur, mais aussi le silence : chaque pas s'entend.
- **Ne pas se faire avoir deux fois.** Un endroit fouillé pour rien intéresse moins la créature pendant 45 s : lancer au même endroit marche moins bien.
- **Fouiller.** Une créature qui voit le joueur entrer ouvre la bonne porte et le tire dehors. Une créature qui l'a perdu de vue
  va parfois écouter 4 s devant une cachette proche : souffle, radio ou mouvement la font ouvrir. Sinon elle s'en va.
- **La Veilleuse** n'entend rien. Un casier fermé cache la lampe, le dessous d'un lit non.

## Poser dans le niveau

Rien n'est posé par script. `py stealth_setup.py` (compris dans `py setup_game.py`) ne crée que les touches.

1. **Hiding Spot** (Place Actors, chercher « Hiding Spot »).
   - Casier : choisir les meshes `Body` et `Door`. Le pivot de la porte doit être sur les gonds, et la porte posée fermée.
   - Dessous de lit ou de table : pas de `Door`, décocher `Hides Light` sur `Spot`, baisser la boîte et le repère `View`.
   - Meuble déjà posé (un lit, un casier à fouiller) : ajouter un composant `Hiding Spot` à son Blueprint.
   - La boîte doit dépasser un peu du mesh, sinon on vise le meuble et pas la cachette. `View` est l'endroit des yeux, flèche vers
     l'extérieur. Laisser un mètre libre devant : le joueur en sort et la créature s'y tient.
   - Deux ou trois par zone où rôde quelque chose. Une cachette près d'un point de réparation, jamais juste à côté.
2. **Throwable Prop** : une boîte par défaut. Pour une bouteille : choisir le mesh, écrire « bouteille », cocher `Breaks`.
   Trois ou quatre par zone, visibles, avant l'endroit où on en a besoin.
3. **Noise Surface Volume** : la boîte autour d'un caillebotis ou de verre brisé (`Step Scale` 1,8), ou d'un tapis (0,5).

`py check_level.py --step 7` relit le tout.

## Régler

| Où (Project Settings > Game) | Quoi |
|---|---|
| Stealth | exposition, souffle, force du lancer, nombre d'objets |
| Stealth: Creatures | effet de l'ombre, murs, ponts, chances de fouiller une cachette |
| Stealth: Ship | ronron de chaque zone |
| Stealth: Radio | bruit de l'oreillette, debout et accroupi |
| Stealth: Flashlight | ce que montre une lampe tamisée |

La lampe et la dynamo se règlent sur le composant Flashlight Equipment du joueur, le bruit des portes sur chaque `Ship Door`.

Console : `stealth.status` (exposition, bruit, souffle), `stealth.carry` (un objet à lancer), `creature.Debug 1`.

## Sauvegarde

Les objets portés, les objets posés ou tombés et la lampe tamisée. Une partie sauvée dans une cachette reprend juste devant.

## Retirer

| Désactiver | Ce qui part |
|---|---|
| `StealthCreatureBridge` | Les créatures entendent à travers les murs, ne fouillent plus, l'ombre ne compte plus que pour leurs yeux. |
| `StealthShipWorldBridge` | Le ronron des machines. |
| `StealthDialogueBridge` | Le bruit de la radio. |
| `StealthFlashlightBridge` | Une lampe tamisée se voit autant qu'une autre. |
| `PlayerHUDStealthBridge` | Les jauges. |
| `Stealth` et ses cinq ponts | Tout, sauf les portes discrètes, la lampe tamisée et la dynamo. |

Retirer aussi la lampe tamisée et la dynamo : enlever leurs touches, ou mettre `Crank Per Second` à 0.

## Ajouter un bruit

En C++, une ligne, et tout ce qui écoute l'entend : `UGameplayNoiseSubsystem::Report(this, Location, Loudness, Source, MaxRange, Tag)`.
`Tag` est le genre de bruit : un sol bruyant n'agit que sur les pas. Repères : 0,1 un souffle, 0,3 une voix, 0,6 une boîte qui
tombe, 1 et plus une arme.
