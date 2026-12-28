# Le vaisseau organique (croissance qui envahit les zones)

Quelque chose pousse dans le vaisseau. Ça part des gaines techniques et de la ferme hydroponique, ça gagne les zones voisines avec le temps du vaisseau, ça ferme des portes, ça étouffe l'éclairage, ça ronge des cloisons, ça gâte les réserves. On peut le couper (ça repousse) ou le brûler (ça tient plus longtemps), et tuer ses cœurs.

## Ce que vit le joueur

- **Quatre stades par zone**, lisibles depuis le sol :
  - *Spores* : taches, odeur, poussière qui bouge seule. Rien ne gêne encore.
  - *Rampante* : veines sur les murs et le sol, premiers filaments dans les angles. Les réserves commencent à se gâter.
  - *Envahissante* : les membranes ferment les portes, l'éclairage de la zone étouffe (incident « Végétation dans les installations »), les panneaux faibles cèdent et ouvrent des passages.
  - *Engloutie* : portes, courant et éclairage de la zone touchés, cloisons étanches soudées par la croissance.
- **Elle avance toujours**, comme le reste des problèmes du vaisseau, sans game over. Réglages actuels (temps réel, jeu non accéléré) : si personne ne fait rien, les gaines sont envahies en ~45 min et englouties en ~1 h 15 ; le pont technique des quartiers devient rampant vers 2 h ; le hall des quartiers est touché après 5 h (voir Docs/Equilibrage).
- **Elle se nourrit du vaisseau** : une coupure de courant l'accélère (noir, chaud, plus de filtration), un incendie la brûle et l'arrête, une brèche de coque la ralentit (vide et froid).
- **Elle crée des raccourcis** : une brèche (grille, cloison mince) rongée jusqu'au bout cède pour de bon. Derrière, un passage ou un raccourci que le joueur n'avait pas.
- **Se défendre** :
  - **Couper** (couteaux, haches : armes de mêlée sans type ou Damage.Kind.Blade) : rapide, mais ça repousse en 4 h de jeu (5 min) et ça émousse la lame.
  - **Brûler** (chalumeau à main, touche T maintenue, 20 s de carburant ; armes Damage.Kind.Fire) : ça ne repousse qu'après 12 h de jeu et ça retire un peu de croissance à la zone.
  - Les balles et les coups de tuyau ne font presque rien.
  - **Tuer un cœur** (il brûle bien, se coupe mal) : la zone perd 30 % et se met à dépérir, sauf si elle est déjà assez envahie pour tenir seule ou si une voisine l'alimente. Il faut alors la brûler aussi.
  - **Réparer** l'incident de la zone remet l'éclairage et les portes pour 4 h de jeu et brûle un peu de la zone (0,25), puis la croissance étouffe tout à nouveau tant qu'elle est là.
- **Envoyer une équipe** : l'incident donne une offre Dispatch « Brûler la végétation » ; une réussite vaut une réparation.
- **Avec les nids** (pont `CreatureNestsGrowthBridge`) : les nids poussent plus vite dans une zone envahie et y ramènent des spores ; une zone engloutie en fait éclore un.
- **Sur la carte du vaisseau**, les salles envahies sont teintées selon le niveau, avec le stade et le nombre de cœurs vivants.

## Choix de conception

- **Un niveau par zone, pas par objet.** Toute la croissance d'une zone lit le même niveau : elle avance même quand le niveau Unreal n'est pas chargé, et tout se sauvegarde en quelques chiffres.
- **Ça pousse, ça ne pop jamais** : les objets passent de pousse à taille réelle en quelques secondes quand le stade change.
- **Pas de level design généré** : la croissance est posée à la main (obstructions dans les portes, brèches sur des panneaux choisis, cœurs dans des recoins). Le script ne crée que des données, une entrée et des Blueprints de base.
- **Un problème de plus pour le tableau de bord**, pas une jauge à part : les dégâts passent par les incidents existants (lampes, portes, carte, annonces).
- **Retirable** : désactiver les 6 ponts puis OrganicGrowth (et ôter les acteurs posés et le chalumeau du joueur).

## Mise en place dans l'éditeur

1. Compiler, puis `py organic_growth_setup.py` dans la console (chalumeau sur le joueur, IA_GrowthTorch sur T, DA_Incident_Growth, matériau provisoire M_Growth, BP_GrowthObstruction / BP_GrowthHeart / BP_GrowthBreach avec des formes de base à remplacer par de vrais meshes organiques).
2. Poser un **BP_GrowthHeart** dans les gaines : Heart Id = `Heart.Ducts`, tag d'acteur `Zone.Technical.Ducts` (ou Area Tag du composant Growth). Un autre dans l'hydroponie : `Heart.Hydroponics`, `Zone.Food.Hydroponics`.
3. Poser des **BP_GrowthObstruction** dans des portes des zones voisines, même tag de zone. Redimensionner Blocker à l'ouverture.
4. Poser un **BP_GrowthBreach** sur un panneau faible ; Link Tags = le Link Tag d'une grille ou d'une trappe (Passages) derrière, ou un tag `Shortcut.*`.
5. Pour l'habillage : n'importe quel Blueprint peut porter un composant **Growth Stage** ; ses primitives taguées `Growth` suivent la croissance (veines sur un mur, racines sur une console). Le matériau reçoit le paramètre `Growth` de 0 à 1.

Réglages : Project Settings > Game > Organic Growth (zones, liens, vitesses, cœurs de départ), Organic Growth: Ship / Passages / Weapons / Zone Resources. Les zones de Millionnaires sont déjà dans Config/DefaultGame.ini.

## Console

`growth.list`, `growth.set <Zone> <0..1>`, `growth.seed <Zone> [quantité]`, `growth.scorch <Zone> [quantité] [heures]`, `growth.advance <heures>`, `growth.heart.kill <Id>`, `growth.reset`.

## Plus tard (idées)

- Améliorations du chalumeau à l'établi (réservoir, portée) et recharges de carburant en loot.
- Leçon du tutoriel « brûler la croissance », ligne MERIDIAN quand une zone passe à « engloutie ».
