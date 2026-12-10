#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "LootZoneProvider.h"
#include "LootSubsystem.generated.h"

class UItemDefinition;

/** One saved stack (soft path so the save never holds a hard object pointer). */
USTRUCT(BlueprintType)
struct LOOTSYSTEM_API FLootSavedStack
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Loot")
	FSoftObjectPath Item;

	UPROPERTY(BlueprintReadWrite, Category = "Loot")
	int32 Quantity = 0;
};

/** Saved state of one container. */
USTRUCT(BlueprintType)
struct LOOTSYSTEM_API FLootContainerState
{
	GENERATED_BODY()

	/** Contents were rolled (never roll twice). */
	UPROPERTY(BlueprintReadWrite, Category = "Loot")
	bool bFilled = false;

	/** Opened at least once by the player. */
	UPROPERTY(BlueprintReadWrite, Category = "Loot")
	bool bOpened = false;

	/** What is still inside. */
	UPROPERTY(BlueprintReadWrite, Category = "Loot")
	TArray<FLootSavedStack> Contents;
};

/** A list of stacks (TMap values cannot be arrays directly). */
USTRUCT()
struct LOOTSYSTEM_API FLootSavedStackList
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FLootSavedStack> Stacks;
};

USTRUCT()
struct LOOTSYSTEM_API FLootSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, FLootContainerState> Containers;

	/** Items injected into containers that were not opened yet. */
	UPROPERTY()
	TMap<FName, FLootSavedStackList> Injections;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLootStateRestored);

/**
 * Memory of the loot for the whole game:
 *  - the zone provider (see ILootZoneProvider) that knows what can be found where;
 *  - the state of every container (filled, opened, what is left), saved through SaveFramework
 *    (global record "Loot"), so a looted locker stays empty after a reload;
 *  - items injected into a container before it is opened (a key, a quest item...).
 */
UCLASS()
class LOOTSYSTEM_API ULootSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- Zone provider -----------------------------------------------------------------------

	/** Provider must implement ILootZoneProvider. The highest priority one is used. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void RegisterZoneProvider(UObject* Provider, int32 Priority = 0);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void UnregisterZoneProvider(UObject* Provider);

	/** The active provider, or null. */
	UFUNCTION(BlueprintPure, Category = "Loot")
	UObject* GetZoneProvider() const;

	// --- Container memory --------------------------------------------------------------------

	bool FindContainerState(FName ContainerId, FLootContainerState& OutState) const;
	void StoreContainerState(FName ContainerId, const FLootContainerState& State);

	/** Forgets every container (new game). Placed containers refill when next opened. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void ResetAllContainers();

	/** Number of containers opened so far (stats, achievements). */
	UFUNCTION(BlueprintPure, Category = "Loot")
	int32 GetOpenedContainerCount() const;

	// --- Injection ---------------------------------------------------------------------------

	/** Puts Item into the container ContainerId when it is next filled or opened (keys, quest
	 *  items). If the container already exists in the world, it receives it right away. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void InjectItem(FName ContainerId, UItemDefinition* Item, int32 Quantity = 1);

	/** Takes (and forgets) what was injected for this container. */
	TArray<FLootSavedStack> ConsumeInjections(FName ContainerId);

	/** Fired after a save was loaded: placed containers reload their state. */
	UPROPERTY(BlueprintAssignable, Category = "Loot")
	FOnLootStateRestored OnLootStateRestored;

	/** Delegate for live containers to receive injections immediately. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnInjectionAdded, FName /*ContainerId*/);
	FOnInjectionAdded OnInjectionAdded;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	struct FProviderEntry
	{
		TWeakObjectPtr<UObject> Object;
		int32 Priority = 0;
	};
	TArray<FProviderEntry> Providers;

	TMap<FName, FLootContainerState> Containers;
	TMap<FName, FLootSavedStackList> Injections;

};
