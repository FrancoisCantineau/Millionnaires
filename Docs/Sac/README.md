# Le sac

**Tab** au clavier, **View** à la manette, ouvre le sac : tout ce que porte le joueur, la place qui reste, et ce qu'on peut
en faire. La même touche le referme. Rien n'a encore été compilé ni vu en jeu.

Rien à poser dans le niveau, rien à modifier dans un Blueprint. Il faut avoir lancé `py setup_game.py`, ou au moins
`py apply_retouches.py`, qui relie la touche.

## Ce qu'on y fait

| Objet | Actions | Plugin à désactiver pour les retirer |
|---|---|---|
| Soin, nourriture, pile | se soigner, manger, changer la pile. Grisé avec la raison si ça ne sert à rien maintenant | `BagScreenConsumablesBridge` |
| Arme portée | prendre en main ou ranger, retirer les balles, poser. On voit l'usure et les balles chargées | `BagScreenWeaponsBridge` |
| Arme restée dans le sac, mains pleines | la prendre et poser celle qu'on a en main | `BagScreenWeaponsBridge` |
| Tout le reste, et tout ce qui précède | en poser un, ou toute la pile | `BagScreenItemsBridge` |

| | Clavier | Souris | Manette |
|---|---|---|---|
| Choisir l'objet | haut, bas | clic | croix ou stick, haut et bas |
| Choisir l'action | gauche, droite | | croix ou stick, gauche et droite |
| Faire | Entrée | clic sur l'action | A |
| Fermer | Échap, ou la touche du sac | | B, ou View |

## Comment ça se comporte

- **Le temps continue.** Fouiller son sac dans un couloir est un risque. L'écran laisse la moitié droite libre pour voir venir.
- Un coup reçu ferme le sac et rend les commandes (`BagScreenCombatBridge`). La faim ou une perte lente ne le ferment pas.
- Tomber, prendre les commandes d'un engin ou la fin de partie le ferment aussi. Il ne s'ouvre pas par-dessus un terminal ou l'établi.
- Un objet posé reste devant le joueur, se reprend, et la sauvegarde le garde. Posé près du même objet, il rejoint sa pile.
- Reprendre un objet sans place affiche « Plus de place dans le sac » (`PlayerHUDItemsBridge`). Avant, il ne se passait rien.

Désactiver `BagScreen` et ses quatre ponts retire tout : la touche ne fait plus rien, comme avant.

## Régler

- Project Settings > Game > **Bag Screen** : action dont les touches referment le sac, événements qui le ferment, autre apparence.
- Project Settings > Game > **Item System** : le mesh d'un objet au sol qui n'a pas de `World Mesh`. Aucun objet du jeu n'en a
  encore : ils ont tous l'air d'un petit sac (`SM_Scifi_Bag`, réduit). Donner un `World Mesh` à chaque objet le remplacera.
- Une action de plus : un pont qui écoute `UBagScreenSubsystem::OnDescribe` (exemple le plus court : `BagScreenItemsBridge`).
- Textes : clés `Bag.*`, `Item.Pile` et `HUD.Item.NoRoom` de `Config/DefaultGame.ini`.

| Console | Effet |
|---|---|
| `bag.open` | ouvre ou ferme |
| `bag.list` | ce que porte le joueur, et les actions de chaque objet |

## À vérifier en jeu

- La taille du petit sac posé au sol, et s'il se vise bien.
- `bag.open` répond « no inventory on it » : le Blueprint du joueur n'a pas de composant d'inventaire.
