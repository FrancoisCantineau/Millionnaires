#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MillionnaireSaveManager.generated.h"

/**
 * The game's save slot. Everything is saved by SaveFramework (actors with a SaveGuid, global
 * saveables such as WorldState, Quests, Incidents, the clock, the player through its Persistent
 * Actor component) in the "ShipSave_0" slot.
 *
 * Autosave: when an event listed in Project Settings > Ship World > Save (AutosaveOnEvents) is
 * published on the event bus, the game is saved on the next frame (at most once per
 * AutosaveMinIntervalSeconds).
 */
UCLASS()
class SHIPWORLD_API UMillionnaireSaveManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Slot used by SaveAll / LoadAll (BP_MapGenerator checks this slot with DoesSaveGameExist). */
	static const FString ShipSlotName;

	UFUNCTION(BlueprintCallable, Category = "Save")
	void SaveAll();

	UFUNCTION(BlueprintCallable, Category = "Save")
	void LoadAll();

	UFUNCTION(BlueprintPure, Category = "Save")
	bool HasSave() const;

	/** Deletes the slot (new game). */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void DeleteSave();

	/** Saves now unless an autosave happened less than AutosaveMinIntervalSeconds ago. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void RequestAutosave();

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	TArray<TPair<FGameplayTag, FDelegateHandle>> AutosaveSubscriptions;
	double LastAutosaveTime = -1.0e9;
	bool bAutosavePending = false;
};
