#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SaveFrameworkSubsystem.generated.h"

class USaveFrameworkSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSaveFrameworkSlotEvent, const FString&, SlotName, bool, bSuccess);
/** Native hook to migrate a file written by an older version, before anything is restored from it. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMigrateSave, USaveFrameworkSaveGame* /*SaveGame*/, int32 /*FromVersion*/);
/** Native hook to refuse a save at a bad moment (player dying...): write a reason to refuse. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnQuerySaveAllowed, FString& /*OutRefusal*/);

/**
 * Single public entry point for the rest of the game. Nothing else in a
 * project should touch USaveFrameworkSaveGame or ISaveable::Execute_* directly —
 * call SaveGame()/LoadGame() here instead.
 *
 * This starter version is synchronous, on purpose, to keep the first
 * version simple and easy to debug. Swap SaveGameToSlot/LoadGameFromSlot
 * for AsyncSaveGameToSlot/AsyncLoadGameFromSlot once it's working, so a
 * save never freezes the game.
 *
 * Versioning: every file records the framework format (SaveVersion) and a free GameVersion.
 * A file written by a NEWER framework is refused (not loaded). An older one goes through
 * OnMigrateSave first.
 *
 * Two ways to load:
 * - LoadGameInLevel (preferred, "Continue"): reopens the level of the save, then applies the save
 *   to it. Everything starts from the level as it was built, so nothing of the abandoned game stays.
 * - LoadGame: applies the save to the level as it is now. What the save does not know about stays.
 *
 * StartNewGame opens a level with every global system back to the state it had when the game was
 * launched (a baseline is captured before the first level begins play).
 *
 * The previous version of each file is kept in "<slot>_Backup" and read if the file is damaged.
 */
UCLASS()
class SAVEFRAMEWORK_API USaveFrameworkSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Format written by this build. 2 = SavedAtUtc, GameVersion, pending global records. */
	static constexpr int32 CurrentSaveVersion = 2;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Writes the slot (OnGameSaved tells the result). The file only holds the current game. */
	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	void SaveGame(const FString& SlotName);

	/** False with a reason while a load is in progress, or if a system refuses (OnQuerySaveAllowed). */
	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool CanSaveNow(FString& OutRefusal) const;

	/** Reopens the level of the save (current level if unknown) and applies the save to it. False: nothing to load. */
	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	bool LoadGameInLevel(const FString& SlotName);

	/** Opens a level (empty: the current one again) with every global system back to its initial state. Files are not touched. */
	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	void StartNewGame(const FString& LevelName);

	/** Name of the current level without the editor's prefix, as written in the files. */
	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	FString GetCurrentLevelPackageName() const;

	/** Level and date of a file (to show it in a menu). */
	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool GetSaveInfo(const FString& SlotName, FString& OutLevelName, FDateTime& OutSavedAtUtc) const;

	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	void LoadGame(const FString& SlotName);

	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool DoesSaveExist(const FString& SlotName) const;

	/** Deletes the slot, its backup, and forgets any state still waiting to be applied (start a new game). */
	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	void DeleteSave(const FString& SlotName);

	/** Game data version written into every file (for the game's own migrations). */
	UPROPERTY(BlueprintReadWrite, Category = "SaveFramework")
	int32 GameVersion = 0;

	/** After a save attempt (show a "saving" icon, log...). */
	UPROPERTY(BlueprintAssignable, Category = "SaveFramework")
	FOnSaveFrameworkSlotEvent OnGameSaved;

	/** After a load attempt. */
	UPROPERTY(BlueprintAssignable, Category = "SaveFramework")
	FOnSaveFrameworkSlotEvent OnGameLoaded;

	FOnMigrateSave OnMigrateSave;

	FOnQuerySaveAllowed OnQuerySaveAllowed;
	/**
	 * Name of the file written for a slot: the slot itself, or "<prefix>_<slot>". Automatic tests must never
	 * write over the player's save: their game (instance named "GameTestInstance...", see GameTestWorld.h in
	 * GameplayCore) and any run with -SaveSlotPrefix=<prefix> keep files of their own.
	 */
	FString GetFileSlot(const FString& SlotName) const { return FilePrefix.IsEmpty() ? SlotName : FilePrefix + TEXT("_") + SlotName; }


	/** True while LoadGame is restoring (components can skip side effects such as sounds). */
	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool IsLoading() const { return bIsLoading; }

	/** True between LoadGameInLevel / StartNewGame and the moment the new level has its state. */
	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool IsTravelPending() const { return bResetOnNextWorld || PendingLoad != nullptr; }

private:
	FString GetBackupSlot(const FString& SlotName) const { return GetFileSlot(SlotName) + TEXT("_Backup"); }

	/** Reads and migrates a file, falling back to the backup if it is damaged. Null: nothing usable. */
	USaveFrameworkSaveGame* ReadSlot(const FString& SlotName) const;

	void ApplySave(USaveFrameworkSaveGame* SaveGameObject, const FString& SlotName);

	/** The actors of a level exist and have not begun play. */
	void OnWorldActorsInitialized(const UWorld* World);

	void CaptureBaseline();
	void RestoreBaseline();

	void ApplyPendingLoad();

	void TravelTo(const FString& LevelName);

	/** File waiting for its level to be open. */
	UPROPERTY(Transient)
	TObjectPtr<USaveFrameworkSaveGame> PendingLoad;

	FString PendingLoadSlot;

	/** State of each global system before the first level began play. */
	UPROPERTY(Transient)
	TMap<FName, FInstancedStruct> Baseline;

	bool bBaselineCaptured = false;
	bool bResetOnNextWorld = false;
	bool bIsLoading = false;
	/** Before the name of every file. Empty in a normal game. */
	FString FilePrefix;
};
