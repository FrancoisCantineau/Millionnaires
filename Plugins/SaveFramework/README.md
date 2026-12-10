# SaveFramework

Plugin de sauvegarde générique et découplé, réutilisable entre projets.
Le plugin ne connaît **aucun** type de gameplay — il ne manipule que
`ISaveable`, des GUID et des `FInstancedStruct`.

## Installation

Copie le dossier `SaveFramework/` dans `Engine/Plugins/` (partagé entre
tous tes projets) ou dans un repo Git séparé que tu ajoutes en submodule
au dossier `Plugins/` de chaque projet. Active-le dans chaque `.uproject`.

## Structure

```
Source/SaveFramework/
├── Public/Core/    Private/Core/     ← ISaveable, SaveGuidComponent, Registry, Subsystem, SaveGame
├── Public/Serialization/  Private/Serialization/   ← vide pour l'instant
├── Public/Runtime/  Private/Runtime/                ← USaveFrameworkWorldState
└── Public/Editor/   Private/Editor/                 ← vide pour l'instant (outils éditeur)
```

Les dossiers encore vides existent pour ne pas avoir à réorganiser tout le
plugin le jour où un vrai besoin y arrive — mais ils restent vides tant que
ce besoin n'existe pas concrètement sur un projet.

## Ce qu'il contient (v1)

- `ISaveable` — interface pour le **custom** (HP, quêtes, inventaire...), optionnelle
- `USaveGuidComponent` — GUID stable + gère seul le **générique** (position, actif/visible), sans code custom nécessaire
- `USaveableRegistrySubsystem` — liste en mémoire des composants actuellement chargés
- `USaveFrameworkWorldState` — point d'entrée unique pour agir sur un acteur par GUID, chargé ou non (`SetState`) ; si l'acteur n'est pas chargé, le changement est appliqué automatiquement à son prochain `BeginPlay()`
- `FSaveableActorReference` — référence design-friendly (drag-drop d'acteur en éditeur, même dans un niveau non chargé), résolue en GUID stable — à utiliser depuis un orchestrator ou tout autre système externe
- `USaveFrameworkSaveGame` — conteneur de données pur (générique + custom par acteur)
- `USaveFrameworkSubsystem` — `SaveGame(SlotName)` / `LoadGame(SlotName)`, lit le Registry, écrit générique + custom
- `UGlobalSaveableRegistrySubsystem` — pour les systèmes qui vivent toute la session (pas d'acteur, pas de GUID) : quêtes, économie, résultat d'une génération procédurale

## Systèmes globaux (session entière, pas d'acteur)

Certaines données n'appartiennent à aucun acteur placé — un manager de
quêtes, un système d'économie, le résultat d'une génération procédurale de
niveau. Ces systèmes vivent toute la session (typiquement un
`GameInstanceSubsystem`), donc pas de notion de "chargé/déchargé", pas
besoin du WorldState. Ils réutilisent `ISaveable` tel quel — le contrat
(`CaptureState`/`RestoreState`) est identique à celui des acteurs, seule
l'identité change : un `FName` unique choisi à l'enregistrement, au lieu
d'un GUID.

```cpp
UCLASS()
class UMyPersistentSystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

	virtual void Initialize(FSubsystemCollectionBase& Collection) override
	{
		if (UGlobalSaveableRegistrySubsystem* Registry = GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>())
		{
			Registry->RegisterGlobalSaveable(TEXT("MyPersistentSystem"), this);
		}
	}

	virtual FInstancedStruct CaptureState_Implementation() const override { /* ... */ }
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override { /* ... */ }
};
```

`SaveGame()`/`LoadGame()` traitent ces entrées exactement comme les
acteurs, dans une map séparée (`GlobalRecords`, clé `FName` plutôt que
`FGuid`) — même mécanique, deux échelles différentes.

Ne pas enregistrer un objet ici juste parce que c'est possible : le
critère, c'est un état persistant qui n'est pas déjà couvert par un autre
système (un `GameMode` ou un `HUD` n'en ont généralement pas besoin).

## Le contrat du WorldState

`USaveFrameworkWorldState` est la source de vérité **uniquement pour ce qui
est déchargé**. Un acteur chargé reste maître de son propre état (sa vraie
transform, son propre custom en mémoire) — le WorldState ne garde rien
pour lui en double. L'état n'existe dans le WorldState que le temps d'une
transition : `SaveGuidComponent` l'y dépose juste avant de décharger
(`EndPlay`), et le récupère + l'efface juste après avoir rechargé
(`BeginPlay`).

Ce n'est **pas** "l'état reste en permanence, les acteurs viennent juste le
consulter" — ce modèle-là obligerait à répercuter chaque changement de
gameplay (une caisse poussée par la physique, par exemple) dans le
WorldState en continu pour rester synchronisé, sous peine d'un état
périmé pendant que l'acteur est chargé. Une seule vérité à la fois, remise
à la frontière chargé/déchargé, évite complètement cette classe de bug.

## Comment un orchestrator bouge un acteur non chargé

```
Orchestrator (via FSaveableActorReference.CachedId)
    │
    ▼
USaveFrameworkWorldState.SetState(Guid, Patch)  // ex: FSaveableStatePatch::MakeTransform(NewTransform)
    │
    ├── Acteur chargé → SaveGuidComponent applique tout de suite
    │
    └── Acteur pas chargé → stocké, rien d'autre ne se passe
                │
                ▼
        (l'acteur charge, plus tard, peu importe quand ni pourquoi)
                │
                ▼
        SaveGuidComponent::BeginPlay() → reprend possession de son état laissé en dépôt → s'applique
```

L'orchestrator n'appelle jamais un acteur ou un composant directement — il
ne parle qu'au `USaveFrameworkWorldState`, avec un GUID. Ça marche pareil que
l'acteur soit déchargé par streaming, dans un niveau différent non ouvert,
ou tout simplement pas encore spawné.

## Ce qu'il ne contient PAS encore (à ajouter seulement quand un vrai besoin apparaît)

- Sauvegarde async (la v1 est synchrone pour rester simple à débugger)
- Versioning / migration de structs
- Gestion des acteurs spawnés dynamiquement (spawn records)
- Backends multiples (cloud, Steam...)
- Détails-panel customization pour `FSaveableActorReference` (résolution auto sans appel manuel à `RefreshCachedId()`)

Ne les ajoute pas avant d'en avoir besoin sur un projet réel — c'est le
piège classique qui transforme un plugin "propre" en usine à gaz.

## Générique vs custom : deux canaux séparés, jamais un catalogue de fonctions

`USaveFrameworkWorldState` expose volontairement deux fonctions génériques
(`SetState`) et une seule fonction custom générique
(`ApplyCustomState`) — pas une fonction par comportement (`OpenDoor`,
`RotateActor`, `PlayAnimation`...). Le WorldState ne sait jamais ce qu'il y
a dans un `FInstancedStruct` custom ; c'est l'acteur, via `ISaveable`, qui
décide quoi en faire (jouer une Timeline, un son, un Niagara...).

```
Orchestrator
    │
    ├── SetState(Guid, FSaveableStatePatch)        ─ générique, géré par SaveGuidComponent
    │
    └── ApplyCustomState(Guid, FInstancedStruct)   ─ custom, géré par ISaveable de l'acteur
```

Les deux canaux fonctionnent à l'identique, chargé ou pas :

## Ce que `SaveGame()`/`LoadGame()` garantissent

- Un changement fait via `USaveFrameworkWorldState` (générique OU custom) sur un
  acteur déchargé est **écrit sur disque** dès le prochain `SaveGame()`,
  récupéré par l'acteur ou pas — rien n'est perdu si le jeu ferme avant que l'acteur ne
  recharge.
- Un `LoadGame()` réinjecte dans le `USaveFrameworkWorldState` l'état (générique
  ET custom) de tout acteur pas encore chargé, pour qu'il s'applique
  automatiquement dès que cet acteur charge — même plus tard dans la même
  session, pas seulement après un redémarrage.

## Exemple : brancher une porte (générique seulement, pas de custom)

```cpp
// ADoor.h — même pas besoin d'implémenter ISaveable pour la position/l'état actif
UCLASS()
class ADoor : public AActor
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere)
	USaveGuidComponent* SaveGuid;
};
```

C'est tout. Place-la dans le niveau, elle est automatiquement suivie en
position et en actif/inactif par `SaveGame()`/`LoadGame()`, et manipulable
à distance par `USaveFrameworkWorldState.SetState()` — sans une ligne de code
supplémentaire.

## Exemple : ajouter du custom (un état "ouvert" propre à la porte)

```cpp
// FDoorSaveData.h — struct spécifique au JEU, PAS dans le plugin
USTRUCT()
struct FDoorSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	bool bOpen = false;
};

// ADoor.h
UCLASS()
class ADoor : public AActor, public ISaveable
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere)
	USaveGuidComponent* SaveGuid;

	UPROPERTY()
	bool bOpen = false;

	virtual FInstancedStruct CaptureState_Implementation() const override
	{
		FDoorSaveData Data;
		Data.bOpen = bOpen;
		return FInstancedStruct::Make(Data);
	}

	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override
	{
		if (const FDoorSaveData* Data = InState.GetPtr<FDoorSaveData>())
		{
			bOpen = Data->bOpen;
			// synchronise le visuel (jouer l'anim déjà ouverte, etc.)
		}
	}
};
```

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/SaveFramework`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `USaveGuidComponent` | Drop this on any actor to give it a stable identity (GUID) across sessions AND generic persistence behaviour (position, active/visible) handled automatically — no custom code required. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UGlobalSaveableRegistrySubsystem` | Registry for session-long systems that need persistence but aren't tied to a placed actor with a GUID — a quest manager, an economy system, a procedural map generator's result. |
| `USaveFrameworkSubsystem` | Single public entry point for the rest of the game. |
| `USaveFrameworkWorldState` | CONTRACT: USaveFrameworkWorldState is the source of truth ONLY for actors that are NOT currently loaded. |
| `USaveableRegistrySubsystem` | Tracks which SaveGuidComponents are currently loaded, so other systems (the save subsystem, the world state) never have to search the world. |

### Interfaces to implement

| Class | |
|---|---|
| `ISaveable` | Something that writes its state into a save record and reads it back (actors, components, subsystems). |

### Blueprint function libraries

| Class | |
|---|---|
| `USaveFrameworkFunctionLibrary` | Small Blueprint-facing utilities. |

<!-- END GENERATED -->
