# Ambiance, loot et vaisseau vivant

Sept plugins, chacun retirable en le désactivant. Ils ne se connaissent pas : tout passe par le bus d'événements (GameplayCore) et par deux petits contrats (`ILockableInterface`, `ILootZoneProvider`).

| Plugin | Rôle | Dépend de |
|---|---|---|
| Atmosphere | Tension (0 à 1) avec rythme montée / pic / répit, zones d'ambiance sonore, frayeurs placées autour du joueur, retour écran | GameplayCore |
| AtmosphereShipWorldBridge | Les lampes et haut-parleurs du vaisseau jouent les frayeurs ; l'obscurité nourrit la tension ; l'interphone diffuse les voix | Atmosphere, ShipWorld |
| LootSystem | Tables de loot, conteneurs fouillables (casiers, frigos, corps...), bruit de fouille, mémoire sauvegardée, corps fouillables | InventorySystem, InteractionContracts, SaveFramework |
| AccessControl | Serrures : clés (ids hiérarchiques), codes appris, forcer au pied-de-biche (bruyant), déverrouillage à distance | idem |
| ShopSystem | Vitrines automatiques à bras articulé, crédits = objets, stock sauvegardé, rachat des objets de valeur | idem |
| CrewRescue | Membres d'équipage perdus : salles fermées, clé cachée, appels à l'aide, conditions, recrutement, retour | idem |
| ShipLife | Petits événements du vaisseau (annonces, téléphone, ascenseur vide...), documents et enregistrements audio | GameplayCore, InteractionContracts, SaveFramework |

Fait par d'autres fils et branché ici : `ZoneLootBridge` (Dispatch : la distribution d'objets par zone remplit les conteneurs), `CreatureAI` (publie `Event.Threat.*`), `PlayerRecovery` (`Event.Crew.MemberDown` rend le corps fouillable), Dispatch (écoute `Event.Crew.Arrived` pour ajouter le recruté).

## 1. La peur : Atmosphere

**Tension.** `UTensionSubsystem` (un par monde) additionne :
- des impulsions venues du bus (règles du `UTensionProfile`, bouton *Fill Default Event Rules*) : créature qui repère le joueur 0,45, attaque 0,6, réapparition 0,55, incident 0,2, mission qui s'aggrave 0,15, casier ouvert 0,03... ;
- la proximité des menaces : tout acteur taggé `Atmosphere.Threat` (posé par CreatureAI) près de l'écoute, bonus s'il est visible ;
- des sources durables : obscurité autour du joueur (pont lumières), zone sans courant.

Bandes Calm / Uneasy / Tense / Panic (avec hystérésis) et rythme à la Left 4 Dead : quand la tension reste au-dessus de 0,7 pendant 4 s c'est le **pic**, puis un **répit** de 30 à 60 s où plus aucune frayeur n'est lancée. Publie `Event.Atmosphere.TensionChanged / Peak / Lull / BuildUp` (les créatures peuvent se calmer pendant le répit).

**Ambiance sonore.** `AAmbienceZoneVolume` (boîte) + `UAmbienceProfile` : couches de fond (bourdonnement, ventilation, coque) dont le volume et la hauteur suivent la tension, fondu entre zones, profil « sans courant » distinct. Les **frayeurs** (`FAmbienceScare`) sont des sons placés autour (derrière, à côté, au-dessus, en dessous, loin), avec poids, plage de tension, cooldown, et des tags de commande : `Atmosphere.Scare.LightSputter / LightBlackout / LightCascade / SpeakerGlitch` que le pont exécute sur les vraies lampes et haut-parleurs.

**Écran.** `UTensionFeedbackComponent` sur le joueur : vignette, grain, aberration, désaturation dosés par la tension, sans toucher au post-process du niveau quand tout est calme.

Console : `atmo.tension.add 0.3`, `atmo.tension.debug`, `atmo.tension.phase 0|1|2` (avec le directeur de rythme : `pacing.phase`, voir `Docs/Rythme`), `atmo.scare [nom]`, `atmo.ambience.debug`.

## 2. Loot FPS : LootSystem

`ALootContainer` (casier, frigo, caisse à outils, bureau, valise, coffre) : porte à charnière ou tiroir animé, verrouillable, **fouille** de 1,2 s qui fait du bruit (les créatures qui entendent viennent voir), puis « Tout prendre ». Contenu tiré à la première ouverture puis **sauvegardé** : on retrouve un casier vidé à l'identique.

Ordre de remplissage : objets fixes → distribution de zone (fournie par `ZoneLootBridge` : un frigo de la cuisine donne de la nourriture si le Dispatch ne l'a pas déjà vidée, sinon il est vide) → `ULootTable` (entrées pondérées, sous-tables, garantis, chance vide). `EmptyChance` 15 % par défaut : la déception fait partie de la tension.

`ULootableBodyComponent` : sur un pion, il devient fouillable quand un événement du bus le désigne (par défaut `Event.Crew.MemberDown`). Fouille de 2 s, tout l'inventaire du corps passe au joueur.

Autres systèmes : `Event.Loot.InjectItem` (Sender = conteneur, Payload = objet) glisse un objet dans un conteneur, c'est ainsi que CrewRescue cache les clés.

## 3. Serrures : AccessControl

`UAccessLockComponent` sur une porte ou un conteneur : essaie dans l'ordre la clé (fragment `UKeyItemFragment`, `Key.Quarters` ouvre `Key.Quarters.Cabin12`), le code s'il est connu (appris en lisant un document), puis le forçage avec un outil (`Item.Tool.Crowbar`) : plusieurs secondes, du bruit à chaque seconde, interrompu si on s'éloigne. Sinon il dit ce qu'il faut (« Badge de sécurité requis »). Déverrouillage à distance sur événement (panneau de sécurité, courant rétabli).

## 4. Magasins : ShopSystem

`AShopKiosk` : une vitrine en verre, des emplacements, un bras robotisé à deux segments (IK) qui va chercher l'objet, le dépose dans une trappe, revient. Petits tremblements, et un écran qui salue encore des passagers disparus (« Bonne soirée, Mme Delacroix »). L'argent est un objet (fragment `UCurrencyItemFragment`), donc il se loote, se perd à la mort, se range. Acheter = viser l'article, confirmer ; vendre = viser la vitrine avec un objet de valeur (`Item.Valuable`). Coupure de courant : bras figé, l'objet en route est conservé. Stock sauvegardé.

## 5. Équipage perdu : CrewRescue

- `ACrewRescueSite` posé à la main dans une pièce fermée (chambre froide, cabine, local technique) : porte (`RoomDoor`), clé (`KeyItem`), conteneurs où la cacher.
- `ACrewRescueDirector` + `UCrewRoster` : à la première partie, choisit 1 ou 2 membres non recrutés, leur donne un site compatible, verrouille la porte, cache la clé dans un des conteneurs. Tout est sauvegardé : même place, même cachette après un rechargement.
- `URecruitableCrewComponent` sur le PNJ : appelle à l'aide (voix sur place et sur l'interphone du vaisseau), se manifeste quand on le voit, dit ce qu'il lui faut (conditions instanciées : « Salle déverrouillée », « Donner un objet » : un médikit, à manger...), puis rentre seul (disparaît hors de vue) ou suit le joueur jusqu'à la salle de commandes (`Crew.RallyPoint`).
- Événements : `Event.Crew.Found / Recruited / Arrived / Distress`, `Event.Intercom.Broadcast`. Le Dispatch ajoute l'agent à `Arrived`.

Console : `rescue.list`, `rescue.reset [all]`.

## 6. Le vaisseau vivant : ShipLife

`UShipLifeDirectorSubsystem` joue toutes les 50 à 120 s (réglable) un petit événement choisi au poids parmi ceux dont la condition passe, hors cooldown et sous leur limite par partie. Jamais pendant un pic de tension.

Un événement (`UShipLifeEventDefinition`) = un repère (`AShipLifeMarker`, posé à la main, filtré par tags, distance, visible ou caché) + une liste d'actions instanciées avec délai : jouer un son (3D ou 2D), publier un événement du bus (donc piloter les lampes, l'interphone, une porte), envoyer un signal au Blueprint du repère (le combiné qui tremble, les portes d'ascenseur qui s'ouvrent), faire apparaître un acteur, poser un tag d'état, enchaîner un autre événement.

L'état du vaisseau (`StateQuery`) contient la bande de tension, la phase de rythme, les incidents en cours (incident, zone, gravité, systèmes touchés) et tout tag posé par un événement ou un Blueprint. Exemple : « annonce de gala » seulement si `Atmosphere.Tension.Calm` ; « coup sur la coque » seulement pendant un incident `Incident.AffectsSystem.Power`.

`AReadableDocument` : note, tablette, enregistreur. Lire peut apprendre un code (`KnowledgeTags` → `Event.Knowledge.Learned` → AccessControl). Le widget de lecture se branche sur `UShipLifeSubsystem::OnDocumentOpened` ; en attendant, le texte s'affiche en debug.

Console : `shiplife.list`, `shiplife.trigger [nom] [force]`, `shiplife.state +Tag|-Tag`.

### Idées d'événements à créer (données seulement)

1. **Annonce du gala** : la voix enregistrée de l'hôtesse invite au dîner du pont 3, sur tous les haut-parleurs. Calme seulement. Le contraste fait peur.
2. **Téléphone d'une cabine vide** : sonne 6 fois, s'arrête quand on approche (repère `ShipLife.Marker.Phone`, caché).
3. **Ascenseur qui arrive vide** : ding, portes qui s'ouvrent devant le joueur, rien (repère visible).
4. **Coup sur la coque** puis cascade de lampes qui s'éteignent vers le joueur.
5. **Fuite de vapeur** sur un tuyau (son + effet), reste quelques minutes.
6. **Boîte à musique** dans une cabine d'enfant, une fois par partie.
7. **Écran qui se rallume** sur le dernier message d'un passager.
8. **Pas au-dessus**, dans les conduits, pendant la montée de tension.
9. **Chariot de service** qui roule tout seul dans un couloir en pente.
10. **Appel de détresse** d'un membre perdu (CrewRescue le fait déjà).

## 7. Mise en place dans l'éditeur

Voir `retouches-blueprint.md` (section « Ambiance, loot, événements ») : composants sur le joueur, profils, volumes, conteneurs, vitrine, site de sauvetage, repères, documents.

## 8. Avis

- **Le contraste fait la peur.** Le luxe intact (musique douce, vitrines polies, annonces de gala) au milieu du désastre est plus inquiétant que des couloirs uniformément sombres. Les répits et les zones calmes sont aussi importants que les pics.
- **Le pied-de-biche est un dilemme**, pas une clé universelle : rapide mais bruyant, il attire les créatures. Les clés et codes récompensent l'exploration.
- **Un seul stock de ressources** (Dispatch + loot) rend chaque choix cohérent : piller la cuisine soi-même, c'est la vider pour les équipes envoyées.
- **Les vitrines automatiques**, dont l'écran continue de saluer des passagers disparus, racontent le vaisseau sans cinématique.
- **À envisager** : se cacher dans un casier (le conteneur devient une cachette, la créature passe devant), et des documents qui révèlent des raccourcis.
