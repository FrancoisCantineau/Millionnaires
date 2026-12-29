# Créatures : IA qui fait peur

Trois plugins, chacun désactivable :

- **LightSense** (base) : mesure la lumière (en lux) qui arrive à un point, à partir des lumières du niveau, avec des traces d'occlusion. Aucune dépendance de jeu.
- **CreatureAI** (fonctionnalité) : le cerveau des créatures, leurs comportements, le directeur de menace.
- **CreatureShipWorldBridge** (pont) : une coupure de lumière dans la zone d'un territoire réveille ses créatures et augmente l'agressivité.

## Principe

Une créature = un pion (BP) + un `CreatureComponent` qui pointe vers un **archétype** (data asset `UCreatureArchetype`) + le contrôleur `CreatureAIController`. Pas d'arbre de comportement : le `CreatureBrainComponent` choisit à chaque réflexion (0,1 s) le comportement au meilleur score parmi ceux de l'archétype. Un comportement s'ajoute, se retire ou se règle dans le data asset, sans code.

Ce que le cerveau sait (`FCreatureKnowledge`) : où est le joueur, s'il le voit, **si le joueur la voit** (frustum de la caméra + lignes de vue + lumière sur la créature), la lumière sur elle et sur le joueur, si le joueur porte une lampe, le dernier bruit entendu, l'agressivité.

Le **directeur** (`CreatureDirectorSubsystem`) rationne la peur :
- jeton *Reveal* : une seule réapparition à la fois, avec un délai (45 s au calme, 12 s sous forte pression), bloqué pendant les accalmies ;
- jeton *Attack* : une seule créature attaque à la fois ;
- jeton *ShadowStep* : téléportation hors de vue espacée de 8 s ;
- agressivité = base 0,25 + 0,2 par palier de pression de mission + bonus de pic + bonus des ponts, ×0,6 pendant une accalmie ;
- créature **signature** rare du directeur (« La Chose ») : ne vient plus d'elle-même. La créature signature du vaisseau est maintenant **La Veilleuse** (plugin ApexCreature, `Docs/Veilleuse/README.md`).

## Les archétypes (créés par `Content/Python/creature_setup.py`)

| Archétype | Ce qu'il fait | Ce qui fait peur |
|---|---|---|
| **Figé** (Lightbound) | Figé tant qu'il est éclairé (pose gelée). Dans le noir il sent le joueur à 25 m, chasse et attaque. | La lampe le fige, mais la batterie baisse et la lampe grésille. Chaque fois qu'on rallume, il est plus près. |
| **Rôdeur** (Stalker, élite) | Vu : il fixe le joueur 0,4 à 1,8 s, puis recule à reculons vers l'ombre. Hors de vue, il contourne (marche ou pas d'ombre) et se poste derrière le joueur, dans le noir, à couvert. Il réapparaît quand le directeur l'autorise. Après 4 apparitions (moins si l'agressivité monte), ou acculé à 2,5 m, il s'enhardit et attaque. Il fait aussi grésiller les lampes autour de lui. | On ne sait jamais où il est. Fuir ne protège pas pour toujours. |
| **Écouteur** (Listener) | Aveugle. Entend les pas (selon la vitesse, accroupi = ×0,25), les atterrissages et les armes. Va voir le bruit, regarde autour, attaque au contact. | Oblige à marcher accroupi. |
| **Mimique** (Mimic) | Rôdeur rapide qui imite des sons (appel, pas) pour attirer le joueur, puis contourne. | Les sons ne sont plus fiables. Ses sons sont à remplir à la main. |
| **Signature** (« La Chose ») | Omnisciente, se fige seulement quand on la regarde (façon statue). Ne vient plus seule : `creature.Signature`. | Ne jamais tourner le dos. |

## Ce qu'elles entendent

Depuis le chantier discrétion (`Docs/Discretion/README.md`), tous les bruits du jeu passent par un seul endroit
(`UGameplayNoiseSubsystem::Report`, plugin GameplayCore) et chaque créature qui entend va voir : portes, pas, armes, réparations,
dynamo, radio, objets lancés, mais aussi portes de cloison, ascenseurs, métro, drones et automates. Un mur ou un pont entre les
deux étouffe le bruit. Une créature trompée par le même genre de bruit s'y intéresse moins pendant 45 s.

## Critique des idées de départ

- Le Figé ne doit pas rendre la lampe toute-puissante : il est lié à la batterie et au grésillement (le Rôdeur fait grésiller les lampes, ce qui libère les Figés). Sinon il devient un simple obstacle.
- Une créature qui fuit toujours quand on la voit rassure. D'où le regard fixe avant de reculer, les réapparitions rationnées et l'attaque finale par derrière.
- Le son fait la moitié de la peur : chaque archétype a des sons (remarquer, figer, défiger, réapparaître, reculer, attaquer, pas d'ombre) à assigner dans son data asset.

## Mise en place dans l'éditeur

1. Compiler (plugins LightSense, CreatureAI, CreatureShipWorldBridge activés dans le .uproject).
2. Output Log, onglet Python : `py creature_setup.py` (`--dry` pour voir sans rien créer). Il crée :
   - les archétypes `DA_Creature_*` dans `/Game/20-Blueprints/Ennemy/Creatures` ;
   - les pions `BP_Creature_*` (copies de `BP_MainEnemy` avec `CreatureComponent`, contrôleur `CreatureAIController`, sans arbre) ;
   - un `NoiseEmitterComponent` sur `BP_MillionnairePlayerBase`.
   « La Chose » (`BP_Creature_Signature`) reste réglée dans `DefaultGame.ini`, avec une chance d'apparition à zéro (`SignatureChanceRange`). Pour la réveiller, enlever cette ligne.
3. Poser des `CreatureTerritoryVolume` (avec un `ZoneTag`, par ex. `Zone.Quarter.Deck2`) et les assigner au champ *Territory* des créatures posées.
4. NavMesh dans toute la zone (les créatures se déplacent et se téléportent sur le navmesh).
5. Assigner les sons dans les data assets.

## Commandes console

- `creature.Debug 1` : état de chaque créature (comportement, lumière, vu ou non) ; `2` ajoute les points cherchés.
- `lightsense.Debug 1` : lux mesurés sur les acteurs qui ont un `LightSenseComponent`.
- `enemyai.DebugVisibility 1` : lignes de vue du test « caché du joueur ».
- `creature.Aggression <0..1>` force l'agressivité (`-1` rend la main au directeur).
- `creature.Signature` fait apparaître « La Chose ». La Veilleuse a ses propres commandes (`apex.*`).
- `creature.Pressure [reset]` monte d'un palier la pression (ou la remet à zéro).

## Calibrer la lumière

Les seuils par défaut sont bas parce que l'éclairage du jeu est sombre : noir < 0,1 lux, éclairé > 0,3 lux, Figé gelé à partir de 0,25 lux. Une lampe torche de 5000 (unité sans dimension) vaut environ 0,3 lux à 5 m. Avec `lightsense.Debug 1`, regarder les valeurs sous une lampe du plafond, dans le faisceau de la torche et dans le noir, puis ajuster dans *Project Settings > Plugins > Light Sense* et dans le comportement *Freeze In Light* de l'archétype.

## Liens avec les autres systèmes

- Bus d'événements : `Event.Threat.Noticed/Lost/Hunting/Attack/Moved/Frozen/Seen/Reappeared/Lure/Disturb/Spawned`. L'ambiance s'en sert pour la musique et le souffle ; `Event.Threat.Disturb` fait grésiller les lampes et la torche autour de la créature.
- `Event.Atmosphere.Lull/Peak` (ambiance) : accalmie = pas de réapparition et agressivité réduite ; pic = bonus.
- `Event.Mission.PressureRaised` (mission) : +1 palier d'agressivité ; remis à zéro en fin de mission.
- Coupure de courant (ShipWorld, via le pont) : les créatures du territoire touché passent en état *Awakened* (perception doublée).

## Ce qui reste de l'ancienne IA

`BT_MainEnemy` et `BP_MainEnemy` marchent toujours : le contrôleur EnemyAI garde son arbre quand le pion n'a pas d'archétype. `BTTask_TeleportToLocation` (vide jusqu'ici) est maintenant implémenté, et les nœuds `IsLit`, `IsSeenByPlayer`, `FindShadowSpot` et les tests EQS `LightLevel` / `VisibleToPlayer` permettent de faire la même chose en arbre de comportement si besoin.
