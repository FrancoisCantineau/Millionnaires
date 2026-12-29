#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MillionnaireSaveManager.generated.h"

class AController;
class APawn;
class USaveFrameworkSubsystem;

/**
 * The game's save slot. Everything is saved by SaveFramework (actors with a SaveGuid, global
 * saveables such as WorldState, Quests, Incidents, the clock, the player through its Persistent
 * Actor component) in the "ShipSave_0" slot.
 *
 * Autosave: when an event listed in Project Settings > Ship World > Save (AutosaveOnEvents) is
 * published on the event bus, the game is saved on the next frame (at most once per
 * AutosaveMinIntervalSeconds). It also saves every AutosaveEveryMinutes, and waits a few seconds
 * when the moment is bad (player dying, load in progress).
 *
 * A menu only needs HasSave, ContinueGame and NewGame. Console: ship.save, ship.load, ship.newgame,
 * ship.saveinfo. The character the player controls is saved even if its Blueprint has no Persistent
 * Actor component: one is added when it is possessed.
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

	/** Applies the save to the level as it is now. ContinueGame is safer: nothing of the current game stays. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void LoadAll();

	/** Reopens the level of the save and puts the game back as it was. False: no save. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool ContinueGame();

	/** Starts from scratch in a level (empty: the current one). The save stays until the next one replaces it. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void NewGame(const FString& LevelName);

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
	/** The player takes a character: it must be in the save. */
	UFUNCTION()
	void HandlePawnControllerChanged(APawn* Pawn, AController* Controller);

	USaveFrameworkSubsystem* GetSaveFramework() const;

	FTimerHandle PeriodicTimer;
	FTimerHandle RetryTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> AutosaveSubscriptions;
	double LastAutosaveTime = -1.0e9;
	bool bAutosavePending = false;
};
