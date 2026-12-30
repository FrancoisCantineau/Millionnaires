# Sauvegarder toute la partie

Écrit sans compiler dans Unreal, jamais joué.

## Ce qui change

Avant, la partie s'enregistrait toute seule, mais **rien ne la rechargeait** (sauf l'ancien générateur de
carte), et plusieurs choses manquaient au fichier.

- **Continuer** : le jeu rouvre le niveau de la sauvegarde, puis remet tout comme c'était. Rien de la partie
  abandonnée ne reste.
- **Nouvelle partie** : chaque système revient à son état du lancement (horloge, incidents, équipage...).
- **Copie de secours** : l'ancien fichier est gardé (`ShipSave_0_Backup`) et lu si le nouveau est abîmé.
- **Sauvegarde automatique** : après une mission, une réparation, un raccourci, un retour d'équipe, un corps
  sauvé, une amélioration, un marché avec un survivant, et toutes les 5 minutes. Au plus une par minute, jamais
  pendant que le joueur meurt.

## Essayer

Le menu pause (Échap, F10 dans l'éditeur) sauvegarde et charge : `Docs/Menu/README.md`. En console :

| Commande | Effet |
|---|---|
| `ship.save` | Sauvegarde maintenant |
| `ship.load` | Continue la partie sauvegardée |
| `ship.newgame [niveau]` | Repart de zéro (le fichier reste jusqu'à la sauvegarde suivante) |
| `ship.saveinfo` | Niveau et date de la sauvegarde |

Un autre menu n'a besoin que de `HasSave`, `ContinueGame` et `NewGame` (Millionnaire Save Manager).
Pour reprendre automatiquement au lancement : Project Settings > Ship World > Save > **Continue On Start**
(coché = le jeu reprend la sauvegarde ; décoché par défaut).

## Ce qui est sauvegardé

| Quoi | Où |
|---|---|
| Heure du vaisseau | `GameClockSaveBridge` |
| Incidents, coupures, étape d'aggravation ; prochain incident aléatoire | ShipWorld |
| Une coupure de départ déjà réparée ne revient pas | ShipWorld (`ShipPowerPanel`) |
| Missions, tableau de bord, campagne de réparation | `MissionSaveBridge`, MissionCampaign |
| Missions déjà faites ou abandonnées pour l'incident en cours | `MissionShipWorldBridge` |
| Argent d'une mission pas encore versé | `MissionShopBridge` |
| Avancement des réparations, pièces déjà posées, vannes tenues | `RepairPointsSaveBridge` (nouveau) |
| Dispatch : équipage, stocks, équipes dehors, offres | Dispatch, `DispatchMissionBridge` |
| Coéquipiers perdus : où ils attendent, qui a rejoint l'équipage, qui est encore en chemin | CrewRescue |
| Ressources, danger et zones connues | ZoneResources |
| Serre, rations et faim de l'équipage | Hydroponics, Provisions |
| Nids, végétation, Veilleuse, météo | leurs plugins et ponts |
| Créatures placées : tuées, blessées, position | `CreatureSaveBridge` (nouveau) |
| Métro, passages ouverts, raccourcis, serrures, terminaux, gravité | leurs plugins |
| Casiers et corps fouillés, boutiques, automates | leurs plugins |
| Coffres simples (contenu, serrure) | `InventorySaveBridge` |
| Objets au sol : ramassés, entamés, lâchés | `ItemSaveBridge` (nouveau) |
| Armes au sol : ramassées, lâchées, avec leur usure | `WeaponSaveBridge` |
| Drone, voiturette, androïdes : place, batterie, dégâts, base | `RemoteOperationSaveBridge` (nouveau) |
| Joueur : place, regard, faim, lampe, inventaire, armes | SaveFramework et ponts |
| Joueur : vie et psychose | `CombatSaveBridge` (nouveau) |
| Relève et corps à terre | `PlayerRecoverySaveBridge` |
| Histoire : fragments trouvés, questions conclues | `StoryArchive` |
| Fin : où en est l'appel, remorqueur en route, choix faits, ce que l'épilogue racontera | Endings |
| Moral, interphone, survivants, sabotage, quêtes, tutoriel, établi | leurs plugins |

Désactiver un pont retire seulement sa ligne.

**Place du joueur.** Il revient au dernier sol ferme où il se tenait debout. Sauvegardé dans un ascenseur, un
wagon, un conduit ou en l'air, il retrouverait sinon un endroit qui a bougé. Un nouvel engin qui transporte
des gens doit porter le tag d'acteur `MovingFloor`.

**Personnage du joueur.** Rien à ajouter dans son Blueprint : les composants de sauvegarde se posent seuls.

## Pas sauvegardé, exprès

- Ascenseurs : la cabine revient à son étage de départ, il suffit de l'appeler. Trains : ils reprennent leur ligne.
- Créatures amenées par un nid, un événement ou la Veilleuse : leur système les ramène.
- Humeur et poursuites des créatures : elles recommencent à chercher.
- Le cadavre d'une créature placée disparaît au chargement.
- Effets de quelques secondes (gel, lampes qui grésillent, sons).

## Limites

- Un seul emplacement de sauvegarde.
- `LoadAll` (l'ancienne fonction) applique la sauvegarde au niveau en cours : un objet ramassé depuis ne
  réapparaît pas. Préférer `ContinueGame`.
- Le chargement montre le niveau à l'état neuf pendant deux images. Il n'y a pas encore de fondu au noir.
- Un objet placé puis renommé ou déplacé dans un autre sous-niveau perd son état dans les anciennes sauvegardes.

## Ajouter quelque chose à la sauvegarde

- Un système global : `ISaveable` + `UGlobalSaveableRegistrySubsystem::RegisterGlobalSaveable`.
- Un système de niveau (world subsystem) : `ISaveable` + un membre `FWorldSaveable`.
- Des acteurs posés ou lâchés dans les niveaux : une classe dérivée de `UWorldActorsSaveSubsystem`
  (voir `ItemSaveBridge`, 40 lignes).
- Une chose du joueur : un composant `ISaveable`, posé par `UPersistentActorComponent::OnActorBeginPlay`
  (voir `InventorySaveBridgeModule.cpp`).
