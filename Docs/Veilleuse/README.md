# La Veilleuse, créature signature du vaisseau

Pas encore compilée ni vue en jeu. Tout ce qui suit est réglable dans des données, rien n'est figé.

## Qui elle est

Quelque chose boit le courant du vaisseau. Une silhouette blanche et lumineuse, lente, qui ne court jamais.
Elle est aveugle et sourde : elle ne sent que la lumière. Personne à bord ne lui donne de nom ; les écrans
parlent de « surtension inexpliquée ».

Elle renverse la règle apprise avec les autres créatures. Partout ailleurs, la lampe protège. Avec elle, la
lampe l'appelle. Il faut éteindre, et rester dans le noir avec ce qui s'y trouve.

| Créature | Ce qui la définit | Ce que le joueur fait |
|---|---|---|
| Figé | figé par la lumière | il éclaire |
| Rôdeur | se cache, revient dans le dos | il surveille |
| Écouteur | aveugle, chasse au bruit | il se tait |
| Mimique | voix volées | il doute |
| **Veilleuse** | attirée par la lumière | **il éteint** |

Les autres ont un territoire. Elle va partout où il y a du courant.

## Rareté et déplacements

Sur l'horloge du jeu (une heure de jeu = 75 secondes réelles) :

- jamais pendant les 20 premières heures (25 minutes réelles) ;
- elle a faim après 24 heures (30 minutes), puis se repose 10 à 18 heures après chaque visite, presque le
  double si on l'a chassée ou affamée ;
- une visite dure au plus 7 heures (moins de 9 minutes), sauf si elle est déjà avec le joueur ;
- elle se réveille loin du joueur et suit le courant de zone en zone, même sans niveau chargé, avec une
  préférence pour la zone du joueur. On peut donc finir une visite sans jamais la voir.

Elle n'entre jamais dans la salle de commandes. Elle n'entre pas non plus dans une zone sans courant, ni dans
les conduits de service, qui n'en ont pas : ce sont des refuges.

## Ce qui l'annonce

1. **De loin** : le journal du Dispatch signale une surtension et sa zone, la carte du vaisseau la montre, le
   métro annonce une tension anormale si elle voyage par les rails, les équipes dehors appellent à la radio.
2. **Tout près** (25 à 45 s avant qu'elle apparaisse) : les lampes montent en intensité par vagues, sans jamais
   grésiller (le grésillement est la signature du Rôdeur). La lampe torche éclaire mieux et se vide plus vite.
3. **Le calme** : les autres créatures arrêtent de chasser autour d'elle. Le silence est l'avertissement.

Elle arrive toujours derrière un mur : on voit d'abord sa lueur au bout du couloir.

## Lui échapper, la repousser

- **Éteindre** et quitter les endroits éclairés. Elle va au dernier endroit éclairé, tâtonne, puis repart. Elle
  peut passer à un bras de distance sans rien sentir. À moins d'un mètre environ, elle nous touche.
- **L'attirer ailleurs** : une baladeuse (`Apex Lure Lamp`, à poser à la main) l'occupe environ 15 secondes, et la
  nourrit à moitié.
- **L'affamer** : couper le courant de la zone (terminal, panneau). Elle part au bout de 30 secondes. On reste sans
  lumière, et il faudra rallumer.
- **La blesser** : environ 300 de dégâts dans une même visite la font partir. Elle ne meurt jamais.
- **Marcher** : elle est plus lente que le joueur. Encore faut-il voir où l'on va.

Son contact fait 45 de dégâts et vide 60 % de la batterie. La mort suit la règle existante (relais d'équipage en
mission, infirmerie sinon). Pas de game over.

## Ce qu'elle laisse

Repue, elle laisse le plus souvent la zone sans courant (80 %). Si elle ne fait que passer, 3 % par zone quittée,
soit environ une visite sur cinq ; jamais plus d'une coupure par visite. C'est la coupure ordinaire
(`DA_Incident_PowerFailure`) : réparable, avec son offre au Dispatch, et elle gagne les zones voisines après 16 heures
de jeu (20 minutes) si personne ne s'en occupe. Celle que le joueur provoque pour l'affamer aussi. Affamée ou chassée, elle ne coupe rien.

En échange, sa lumière nettoie : elle fige les Figés proches, brûle les nids des zones où elle entre et assèche un
peu la végétation. La laisser traverser une zone infestée peut être un choix.

## Liens avec l'existant

| Pont | Effet |
|---|---|
| ApexCreatureAIBridge | son cerveau, son apparition, le calme autour d'elle, les armes |
| ApexCreatureShipWorldBridge | courant, coupures, lampes |
| ApexCreatureFlashlightBridge | lampe torche |
| ApexCreatureZoneBridge | zone du joueur, noms, danger des zones |
| ApexCreatureDispatchBridge | journal, radio, stress et réussite des équipes |
| ApexCreatureNestsBridge | nids |
| ApexCreatureGrowthBridge | végétation |
| ApexCreatureMetroBridge | voyages par les voies ouvertes : rouvrir le métro lui ouvre aussi le vaisseau |
| ApexCreatureDeckMapBridge | carte |

Désactiver `ApexCreature` et ses neuf ponts retire tout. Désactiver un seul pont retire seulement son effet
(sauf le pont IA : sans lui elle n'a plus de comportement).

« La Chose », l'ancienne créature signature provisoire, ne vient plus d'elle-même (`SignatureChanceRange` à zéro dans
`DefaultGame.ini`). `creature.Signature` la fait encore apparaître.

## Mise en place

1. Compiler. `py creature_setup.py` si ce n'est pas déjà fait, puis `py apex_creature_setup.py` : matière
   lumineuse, archétype, pion (copie de `BP_MainEnemy`) et `DA_Apex_Veilleuse`.
2. NavMesh dans les zones. Pour la zone du joueur : des Zone Volumes, ou à défaut des lampes avec leur `ZoneType`.
3. Rien à poser, sauf des baladeuses là où un leurre a du sens.
4. `py sounds_setup.py` après ce script : ses sons provisoires.
5. Plus tard : son modèle, ses animations et de vrais sons.

## Ses sons

Elle n'a pas de gorge : ni souffle, ni claquements, ni pas, ni cri. On n'entend que ce qu'elle fait au courant.

| Moment | Son |
|---|---|
| Présages | `apex_surge` : toutes les lampes enflent, sans direction |
| Son corps | `apex_hum_loop` : un bourdonnement de lampe trop forte, à 30 m, qui respire avec sa lumière et s'éteint avec elle |
| Elle boit | `apex_drink` : le courant monte, s'amincit, le filament claque en refroidissant |
| Sa main se lève | `apex_reach`, pendant les 0,7 s où l'on peut encore reculer |
| Contact | `apex_touch` |
| Baladeuse allumée | un ronronnement léger, à 9 m |

## Régler

- Rareté, durée, présages, distance : `DA_Apex_Veilleuse`.
- Vitesse, dégâts, portée des sens, ce qui la tente : `DA_Creature_Veilleuse` (Seek Light, Drain Touch).
- Chemins, refuges, difficulté (`AppetiteMultiplier`) et ponts : `DefaultGame.ini`, sections `ApexCreature*`.

## Commandes

`apex.status`, `apex.debug 1`, `apex.wake [zone]`, `apex.near`, `apex.show`, `apex.leave`, `apex.reset`.
Avec `creature.Debug 1` et `lightsense.Debug 1` pour voir ce qu'elle poursuit.

## Critique

- **On risque de la croiser trop rarement.** Dans la simulation d'une partie de 5 heures elle fait 5 visites, mais ne
  rencontre le joueur que dans moins d'une partie sur deux. La simulation ne compte que la zone où il se rend, pas
  celles qu'il traverse : à vérifier en jeu. Pour la voir plus : `PlayerPull` et `VisitHours` dans `DA_Apex_Veilleuse`.
- Éteindre et attendre peut devenir ennuyeux. C'est supportable parce qu'elle est rare et que le noir reste
  dangereux dès qu'elle s'éloigne. Si elle devient routine, baisser `AppetiteMultiplier`.
- Les mesures de lumière sont des estimations. Le seuil « éclairé » (0,3 lux) est à régler en jeu, sinon elle verra
  le joueur là où l'écran est noir.
- Un modèle provisoire sans animation lente se verra malgré la lumière. C'est le premier travail d'art à faire.
