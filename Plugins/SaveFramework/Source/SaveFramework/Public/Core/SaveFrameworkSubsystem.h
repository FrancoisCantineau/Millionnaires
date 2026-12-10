#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SaveFrameworkSubsystem.generated.h"

class USaveFrameworkSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSaveFrameworkSlotEvent, const FString&, SlotName, bool, bSuccess);
/** Native hook to migrate a file written by an older version, before anything is restored from it. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMigrateSave, USaveFrameworkSaveGame* /*SaveGame*/, int32 /*FromVersion*/);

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
 */
UCLASS()
class SAVEFRAMEWORK_API USaveFrameworkSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Format written by this build. 2 = SavedAtUtc, GameVersion, pending global records. */
	static constexpr int32 CurrentSaveVersion = 2;

	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	void SaveGame(const FString& SlotName);

	UFUNCTION(BlueprintCallable, Category = "SaveFramework")
	void LoadGame(const FString& SlotName);

	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool DoesSaveExist(const FString& SlotName) const;

	/** Deletes the slot and forgets any state still waiting to be applied (start a new game). */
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

	/** True while LoadGame is restoring (components can skip side effects such as sounds). */
	UFUNCTION(BlueprintPure, Category = "SaveFramework")
	bool IsLoading() const { return bIsLoading; }

private:
	bool bIsLoading = false;
};
