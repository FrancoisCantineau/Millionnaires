#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Core/WorldSaveable.h"
#include "Engine/EngineTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"
#include "WorldActorsSaveSubsystem.generated.h"

class AActor;
class ULevel;

/** One actor of a level: what its bridge captured. Class and transform only for the ones to recreate or move. */
USTRUCT()
struct SAVEFRAMEWORK_API FSavedWorldActor
{
	GENERATED_BODY()

	UPROPERTY()
	TSoftClassPtr<AActor> Class;

	UPROPERTY()
	bool bHasTransform = false;

	UPROPERTY()
	FTransform Transform = FTransform::Identity;

	UPROPERTY()
	FInstancedStruct State;
};

/** The actors of one kind in one level. */
USTRUCT()
struct SAVEFRAMEWORK_API FSavedLevelActors
{
	GENERATED_BODY()

	/** State of the actors placed in the level, by path. */
	UPROPERTY()
	TMap<FName, FSavedWorldActor> Placed;

	/** Placed in the level, but no longer there (picked up, killed...). */
	UPROPERTY()
	TSet<FName> Gone;

	/** Appeared during the game (dropped by the player...), to recreate. */
	UPROPERTY()
	TArray<FSavedWorldActor> Spawned;
};

USTRUCT()
struct SAVEFRAMEWORK_API FWorldActorsSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FString, FSavedLevelActors> Levels;
};

/**
 * Saves every actor of one kind, wherever it is, without adding a component to it: items lying
 * around, creatures, machines, repair points. Placed actors are recognised by their path in the
 * level, the ones that are gone stay gone, and the ones that appeared during the game can be
 * recreated. Each level keeps its own record when the player travels.
 *
 * Derive it in a bridge (one class per kind of actor): RecordKey, IsTracked, CaptureActor and
 * RestoreActor are enough. Nothing else to do: a world subsystem starts by itself.
 *
 * Limits: a placed actor that is gone cannot come back when an older save is applied to the running
 * level (USaveFrameworkSubsystem::LoadGame). LoadGameInLevel has no such limit.
 */
UCLASS(Abstract)
class SAVEFRAMEWORK_API UWorldActorsSaveSubsystem : public UWorldSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Name of the record in the save, unique project-wide. */
	FName RecordKey;

	/** Base class of the actors looked at. */
	UPROPERTY(Transient)
	TSubclassOf<AActor> TrackedClass;

	/** Recreate the actors that appeared during the game. Only if nothing else recreates them. */
	bool bRecreateSpawned = false;

	/** Put placed actors back where they were. */
	bool bSavePlacedTransform = false;

	/** True if this actor of TrackedClass is one of ours. */
	virtual bool IsTracked(const AActor& Actor) const { return true; }

	/** True if a placed actor still exists but no longer counts (a corpse): it will not come back. */
	virtual bool IsGone(const AActor& Actor) const { return false; }

	/** State of one actor. An invalid struct: nothing to remember about it. */
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const { return FInstancedStruct(); }

	/** Gives an actor its state back. A recreated actor has not begun play yet. */
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) {}

	/** A placed actor that must not come back. */
	virtual void RemoveActor(AActor& Actor);

private:
	/** Placed actor alive in the world. */
	TMap<FName, TWeakObjectPtr<AActor>> Tracked;

	/** What is known of this level beyond the live actors: the gone ones, and those of unloaded sublevels. */
	FSavedLevelActors Remembered;

	/** Records of the levels the player is not in. */
	TMap<FString, FSavedLevelActors> OtherLevels;

	FString LevelName;
	FWorldSaveable SaveEntry;
	FDelegateHandle LevelAddedHandle;

	bool IsPlaced(const AActor& Actor) const;
	bool IsToRecreate(const AActor& Actor) const;

	void Track(AActor& Actor);
	void Apply(AActor& Actor, const FSavedWorldActor& Saved);
	void ApplyRemembered(AActor& Actor, FName Key);
	FSavedWorldActor Capture(const AActor& Actor, bool bWithTransform) const;

	void HandleLevelAdded(ULevel* Level, UWorld* World);

	UFUNCTION()
	void HandleActorEndPlay(AActor* Actor, EEndPlayReason::Type Reason);
};
