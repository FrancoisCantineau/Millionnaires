# Progression : améliorer l'équipement avec des matériaux

Plugin **Upgrades** (réutilisable) + 4 ponts : **FlashlightUpgradesBridge**, **WeaponUpgradesBridge**,
**ShopUpgradesBridge**, **DispatchUpgradesBridge**. Désactiver Upgrades retire toute la progression ;
désactiver un pont retire seulement ce lien (la lampe n'est plus améliorée, les crédits ne servent plus à l'établi...).

## La boucle

1. En mission FPS, on fouille : les casiers, caisses à outils, bureaux et valises donnent des **matériaux**
   (des objets empilables). Ils sortent des **stocks de zone** : ce que le joueur prend, le Dispatch ne le trouvera
   plus, et inversement.
2. Retour à la salle de commandes : l'**établi**. On y paie un **rang** d'amélioration avec des matériaux
   (parfois des crédits). Les gros rangs prennent des **heures de l'horloge du vaisseau** : l'atelier travaille
   pendant qu'on repart, et les problèmes du vaisseau continuent de grossir. Un seul chantier à la fois.
3. On peut aussi **fabriquer** (rafistoler l'arme la plus usée, une pile de lampe) et **démonter** les objets
   qui le permettent.
4. Les derniers rangs demandent un matériau rare **ou un plan** trouvé dans le vaisseau (ou appris en parlant à
   l'équipage : un savoir `Event.Knowledge.Learned` du même nom débloque le plan).
5. Les équipiers rapportent des pièces au Dispatch : l'établi peut puiser dans les **réserves de la salle de
   commandes** (ferraille = Resource.Parts, ruban = Resource.Tools, cellules = Resource.Power).

Les améliorations appartiennent à l'atelier, pas à un personnage : si on reprend un autre membre d'équipage après
une mort, il profite des mêmes améliorations.

## Contenu de départ (`Content/Python/upgrades_content.py`)

Matériaux : Ferraille, Pièces mécaniques, Composants électroniques, Câble de cuivre, Ruban adhésif,
Cellule d'énergie, et deux rares : Lentille optique (zones luxe), Supraconducteur (zones industrielles sombres).

| Amélioration | Rangs | Effet |
|---|---|---|
| Batterie de la lampe | 3 | capacité ×1,5 puis ×2 ; rang 3 : consommation -20 %, capacité ×2,5 (supraconducteur, 2 h) |
| Réflecteur et lentille | 2 | portée et intensité : une lumière plus vive fige mieux les créatures qui craignent la lumière |
| Blindage de la lampe | 2 | résiste aux parasites des créatures (-35 %, puis -65 %) ; **plan à trouver** |
| Entretien des armes | 2 | toutes les armes : usure -20 %, enrayages -30 %, puis désenrayage plus rapide |
| Carcasses renforcées | 2 | toutes les armes : durabilité +25 % puis +20 %, moins imprécises une fois usées |
| Chargeur : <arme> | 2 | une par arme à distance : chargeur +25 % puis +20 % et rechargement plus rapide |

Recettes : Rafistoler une arme (+35 durabilité), Révision complète (plan « Manuel de l'armurier »), Pile de lampe.

**Rareté gardée** : aucune recette de munitions, et le chargeur agrandi ne donne pas une balle de plus au total.

## À faire dans l'éditeur (une fois compilé)

1. `py upgrades_content.py` (puis `--overwrite` après réglage des chiffres). Relancer `py dispatch_content.py --overwrite`
   seulement si on veut les nouvelles cellules d'énergie dans les zones (Atelier 3, Réserve 2, Sécurité 2, Soute 6).
2. `py apply_retouches.py` ajoute le composant **UpgradeReceiver** à `BP_MillionnairePlayerBase` (ou à la main).
3. Poser un **AUpgradeWorkbench** dans la salle de commandes, lui donner un mesh d'établi d'un pack.
4. Jouer : `upgrade.list`, `upgrade.give Upgrade.Flashlight.Battery 2`, `upgrade.finish`, `upgrade.learn Schematic.Flashlight.Shielding`.

L'écran intégré (C++) suffit pour jouer. Un vrai Widget Blueprint pourra hériter de `UpgradeWorkbenchWidget`
(fonctions Get...Offers, Buy / Craft / Salvage, événement Refresh) et se régler dans Project Settings > Upgrades.

## Avis franc

- **Le risque n°1 est l'équilibrage**, pas le code. Les chiffres sont des points de départ : il faudra jouer deux ou trois
  boucles et noter combien de matériaux on ramène par sortie. Si on peut tout acheter après deux sorties, la tension
  meurt ; si on ne peut rien acheter, l'établi est décoratif.
- **Les heures de travail sont le meilleur levier** : elles transforment l'amélioration en choix (« je lance la batterie
  et je pars sans, ou j'attends ? ») au lieu d'un simple achat. À garder.
- **Un écran de menu casse l'immersion** dans un jeu d'horreur réaliste. Plus tard : l'établi en diégétique (on pose
  la lampe sur l'établi, l'écran est un terminal dans le monde, l'horloge tourne pendant qu'on regarde).
- **La combinaison** (oxygène, poussée en apesanteur) n'est pas encore branchée : la gravité instable (PR 81) n'est pas
  dans cette branche. Ce sera un pont **SuitUpgradesBridge** d'environ 80 lignes, même modèle que la lampe.
- **La salle de commandes** (portée radio du Dispatch, stockage) se fera de la même façon avec un pont Dispatch.
- Ce qui manque côté jeu : des sons (établi, perceuse), une animation de pose de l'objet, et un vrai mesh d'établi.
