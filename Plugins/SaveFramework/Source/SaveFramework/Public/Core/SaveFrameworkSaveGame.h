#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "StructUtils/InstancedStruct.h"
#include "SaveFrameworkSaveGame.generated.h"

/** One actor's captured state, keyed by its stable GUID in the map below. */
USTRUCT()
struct FSaveFrameworkRecord
{
	GENERATED_BODY()

	// Generic part — always captured for every registered actor, no code required.
	UPROPERTY()
	FTransform Transform = FTransform::Identity;

	UPROPERTY()
	bool bActive = true;

	// Custom part — only populated if the actor implements ISaveable.
	UPROPERTY()
	FInstancedStruct State;
};

/**
 * Pure data container — no logic.
 *
 * Records: per-actor state, keyed by GUID (from SaveGuidComponent).
 * GlobalRecords: per-system state, keyed by the FName chosen when that
 * system registered with UGlobalSaveableRegistrySubsystem — a quest
 * manager, an economy system, a procedural generator's result. No
 * per-instance identity here, just one entry per registered system.
 */
UCLASS()
class SAVEFRAMEWORK_API USaveFrameworkSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Format version the file was written with (see USaveFrameworkSubsystem::CurrentSaveVersion).
	 *  1 = before versioning. Games migrate old files in USaveFrameworkSubsystem::OnMigrateSave. */
	UPROPERTY()
	int32 SaveVersion = 1;

	/** Free version number owned by the game (its own data layout), stored as is. */
	UPROPERTY()
	int32 GameVersion = 0;

	/** When the file was last written (UTC). */
	UPROPERTY()
	FDateTime SavedAtUtc;

	/** Level the game was in ("/Game/40-Levels/L_Ship"), empty in older files. */
	UPROPERTY()
	FString LevelName;

	UPROPERTY()
	TMap<FGuid, FSaveFrameworkRecord> Records;

	UPROPERTY()
	TMap<FName, FInstancedStruct> GlobalRecords;
};
