#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ISaveable.h"
#include "Engine/EngineTypes.h"
#include "Engine/TimerHandle.h"
#include "StructUtils/InstancedStruct.h"
#include "PersistentActorComponent.generated.h"

class UPersistentActorComponent;

/** A persistent actor begins play: the moment to add the components that save a feature on it. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPersistentActorBeginPlay, UPersistentActorComponent& /*Component*/);

/** Saved state of one actor identified by a key, and of its saveable components. */
USTRUCT()
struct SAVEFRAMEWORK_API FPersistentActorSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	bool bHasTransform = false;

	UPROPERTY()
	FTransform Transform = FTransform::Identity;

	/** Control rotation for a pawn (where the player was looking). */
	UPROPERTY()
	FRotator ControlRotation = FRotator::ZeroRotator;

	/** State of the actor itself, if it implements ISaveable. */
	UPROPERTY()
	FInstancedStruct ActorState;

	/** State of each component implementing ISaveable, by component name. */
	UPROPERTY()
	TMap<FName, FInstancedStruct> Components;
};

/**
 * Saves an actor that is SPAWNED rather than placed (the player, a companion...), which a
 * USaveGuidComponent cannot follow because it gets a new identity at every spawn.
 *
 * Add it in Blueprint and give a PersistentKey ("Player"). Every component of the owner that
 * implements ISaveable (hunger, flashlight, weapons...) is saved with it, by component name, so
 * removing a feature plugin simply removes its entry. The record is a global saveable named
 * "Actor.<Key>": if the save is loaded before the actor spawns, the state waits and is applied
 * when the actor appears.
 *
 * Position of the player's character: where it last stood on firm ground. Saved in an elevator, a
 * wagon, a ladder or in the air, it would come back to a place that has moved away. Moving floors
 * are actors with the actor tag "MovingFloor". Crouched counts as not firm (vents: standing up there
 * after a load would leave the character stuck in the wall).
 *
 * Bridges can save more of the actor without touching its Blueprint: listen to OnActorBeginPlay()
 * and add a component implementing ISaveable (with a fixed name), it is saved with the others.
 *
 * With bCarryOverLevelTravel the state also follows the actor through a level change (captured on
 * EndPlay by level transition, applied to the next actor with the same key).
 */
UCLASS(ClassGroup = (Save), meta = (BlueprintSpawnableComponent, DisplayName = "Persistent Actor (by key)"))
class SAVEFRAMEWORK_API UPersistentActorComponent : public UActorComponent, public ISaveable
{
	GENERATED_BODY()

public:
	UPersistentActorComponent();

	/** Actor tag of what carries people around (wagon, elevator cabin, cart). */
	static const FName MovingFloorTag;

	/** Every persistent actor, just before it is registered and receives its saved state. */
	static FOnPersistentActorBeginPlay& OnActorBeginPlay();

	/** Adds a component to the owner unless it already has one of this class. For OnActorBeginPlay listeners. */
	template <typename T>
	T* FindOrAddToOwner(FName ComponentName)
	{
		return Cast<T>(FindOrAddComponent(T::StaticClass(), ComponentName));
	}

	/** Unique name of this actor in the save ("Player"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Save")
	FName PersistentKey = TEXT("Player");

	/** Restore position and view. Off: the actor stays where the game spawned it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	bool bSaveTransform = true;

	/** Save the last firm ground of a player's character rather than its exact position (see the class comment). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save", meta = (EditCondition = "bSaveTransform"))
	bool bSaveLastFirmGround = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	bool bCarryOverLevelTravel = true;

	/** Components NOT to save, by name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	TArray<FName> ExcludedComponents;

	UFUNCTION(BlueprintPure, Category = "Save")
	FName GetGlobalKey() const;

	/**
	 * From now on the owner is someone else in the save (the player left this body: "Player" becomes
	 * "Crew.Mara"), so that the next actor can take the old key.
	 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void SetPersistentKey(FName NewKey);

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsRegisteredInSave() const;

	UActorComponent* FindOrAddComponent(TSubclassOf<UActorComponent> ComponentClass, FName ComponentName);

	/** True if the owner is a player's character standing on a floor that does not move. */
	bool IsOnFirmGround() const;

	/** False: not a player's character, or never on firm ground yet. */
	bool GetFirmGround(FTransform& OutTransform) const;

	void RememberFirmGround();

	FTransform LastFirmGround = FTransform::Identity;
	bool bHasFirmGround = false;
	FTimerHandle FirmGroundTimer;
};
