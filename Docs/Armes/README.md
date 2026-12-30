# Armes rares et fragiles

Personne ne part armé. Une arme se trouve, déjà usée, presque vide, parfois avec un défaut. Elle s'enraye,
elle casse, et chaque balle tirée manque ensuite à quelqu'un. Rien de tout cela n'a encore été joué : les
chiffres viennent du simulateur (`Tools/Balance`) et de suppositions.

## Ce que fait le jeu

| Quoi | Où | Comment |
|---|---|---|
| Usure | `WeaponSystem` | Chaque tir, ou chaque coup qui touche, use l'arme. Usée, elle disperse et s'enraye (**R** pour la débloquer). Une lame émoussée frappe moins fort. Cassée, une arme à feu ne tire plus et une arme de mêlée ne fait plus qu'une fraction de ses dégâts. |
| Défauts | `WeaponSystem` (`WeaponQuirk`) | Une arme trouvée sur trois a un trait : mire tordue, canon scié, étouffée au feutre, lestée... Dix traits, qui se combinent avec toutes les armes. |
| Munitions | `InventoryWeapons` | Une balle = un objet dans le sac. Les fouilles puisent dans le stock `Resource.Ammo` des zones, le même que les expéditions du Dispatch. |
| Porter | `WeaponSystem` | Deux armes au plus (`MaxCarriedWeapons`). Une troisième reste dans le [sac](../Sac/README.md), où on peut l'échanger. Une arme posée garde son état. |
| Réparer | `WeaponUpgradesBridge` | À l'établi. **Rafistoler** : +35, mais l'arme remonte un peu moins haut à chaque fois (45 % au plus bas). **Révision complète** : comme neuve, avec le manuel de l'armurier. **Démonter** : sacrifier une arme pour ses pièces. |
| Équipage | `DispatchWeaponsBridge` | Une arme tenue se donne à l'équipage depuis le terminal du Dispatch ou au râtelier (`DispatchArmoryRack`), et se reprend avec la même usure. Une caisse (`DispatchSupplyLocker`) rend au joueur les balles que l'équipage rapporte. |
| Corps | `WeaponSystem` | Un équipier tombé garde ses armes. Fouiller son corps les reprend ; celles qui n'ont plus de place tombent à côté. |
| Sauvegarde | `WeaponSaveBridge` | Les armes portées sont sauvées avec leur usure, leurs balles, leurs défauts. Celles posées par terre aussi. |
| Créatures | `CreatureCombatBridge` | Armures et faiblesses par espèce, coups qui font chanceler, fuite, mort. Voir plus bas. |
| Nids, végétation | `CreatureNestsCombatBridge`, `OrganicGrowthWeaponsBridge` | Les vrais dégâts de l'arme comptent enfin (tout valait 20 avant). Le feu et les charges détruisent un nid, les balles presque pas. Une lame coupe la végétation et s'y émousse. |

Chaque ligne se retire en désactivant son plugin.

## Les treize armes

| Arme | Dégâts | Durée de vie | Particularité |
|---|---|---|---|
| Couteau de cuisine | 24 | 30 coups | rapide, presque muet |
| Pied-de-biche | 34 | 80 coups | l'arme de tous les jours |
| Clé de coque | 52 | 100 coups | lente ; brise ce que la lumière a figé |
| Matraque de sécurité | 26 | 190 coups | increvable, peu de dégâts |
| Hache d'incendie | 78 | 30 coups | un coup suffit souvent |
| Pistolet de service | 30 | 120 tirs | 10 balles de 9 mm |
| Revolver du commandant | 62 | 75 tirs | 6 balles une à une, traverse |
| Pistolet-mitrailleur | 19 x 3 | 215 tirs | rafales de trois |
| Fusil à pompe | 13 x 8 | 45 tirs | 4 cartouches une à une, s'entend de très loin |
| Cloueur de coque | 12 | 175 tirs | discret, clous dans les ateliers |
| Pistolet de détresse | 65, feu | 20 tirs | un coup, petite explosion |
| Découpeur à plasma | 105, feu et lame | 22 tirs | maintenir pour charger, traverse tout |
| Lanceur de charges | 170, explosion | 12 tirs | 4 mètres de rayon : ne pas rester devant |

Les armes à feu viennent surtout du stock `Resource.Weapons` : sécurité (4) et suites (2). Il n'y en a donc que
quelques-unes dans tout le vaisseau. Les outils viennent des ateliers et des casiers.

## Face aux créatures

| Créature | Craint | Résiste à | Réaction |
|---|---|---|---|
| Le Figé | coups lourds et explosions **quand la lumière le fige** | balles et lames quand il est figé | ne fuit jamais |
| Le Rôdeur | lames, feu | balles | s'enfuit à la moitié de sa vie, revient furieux |
| L'Aveugle | explosions, coups lourds | lames | accourt vers le tireur, fuit à 25 % |
| L'Écho | feu, balles | rien | fuit à 60 % |
| La Chose | rien | tout | chancelle, ne recule pas |
| La Veilleuse | assez de dégâts d'un coup la chasse | | ses propres règles (`Docs/Veilleuse`) |

Toute créature touchée sait d'où vient le coup. Chanceler coupe son attaque, puis elle est tranquille
quelques secondes : on ne peut pas la bloquer sur place. Morte, son cerveau s'arrête.
Réglages : Project Settings > Game > *Creatures and Weapons*.

## Dans l'éditeur (une fois le C++ compilé)

1. `py weapons_content.py`, avant `upgrades_content.py` et `sounds_setup.py` : armes, défauts, munitions, objets,
   composants du joueur, touches. `--overwrite` pour refaire après un changement de tableau.
2. Vérifier la tenue en main de chaque arme : `Attach Offset` de la donnée (main) ou `Camera Offset` (sans bras).
   Les armes de mêlée sont des formes simples en attendant de vrais meshes.
3. Poser à la main dans la salle de commandes un *Dispatch Armory Rack* et une *Dispatch Supply Locker* (objet
   `DA_Ammo_Pistol`), avec un mesh chacun.
4. Si les zones existaient déjà : `py dispatch_content.py --overwrite` pour les nouveaux stocks de munitions.

## Touches

Clic gauche : attaquer (maintenir pour le découpeur). **R** : recharger ou débloquer. **Molette vers le bas** : arme
suivante. **H** : ranger. **J** : poser.

Pendant un télépilotage, l'arme est rangée et ces touches ne font rien (**H** pour la ressortir ensuite). Un évanouissement
la range aussi.

## Console

`weapons.list`, `weapons.give /Game/30-Game_Settings/Data/Weapons/Arsenal/DA_Weapon_PumpShotgun 0.5`,
`weapons.wear 0.2` (état de l'arme en main), `weapons.patch 35` (rafistoler), `weapons.patch` (révision).

## Réutiliser ailleurs (roguelike compris)

`WeaponSystem` seul suffit : une arme est un asset `WeaponData`, sans Blueprint, et `FWeaponState` décrit un
exemplaire (état, balles, défauts) que l'on peut tirer au sort, poser, sauver. `InventoryWeapons` ajoute les objets,
les ponts ajoutent le reste.
