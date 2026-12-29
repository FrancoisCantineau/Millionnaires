#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PassagesShortcutsBridge.generated.h"

class APassageBase;
class UPassageSubsystem;
class USaveFrameworkSubsystem;
class UShortcutSubsystem;

/**
 * PROJECT GLUE between Passages and ShipShortcuts:
 * - a hatch or chute whose LinkTag is set unlocks that shortcut when it becomes passable
 *   (grille kicked out, hatch unscrewed, chute unlocked);
 * - a shortcut unlocked anywhere else opens the passages carrying its tag, and loaded passages
 *   are brought in line with the unlocked shortcuts (level loaded, save loaded);
 * - an elevator whose LinkTag is set is out of service until its shortcut is unlocked (a repair point,
 *   a mission reward...);
 * - an elevator or a bulkhead that nobody can go through (no power, stuck, sealed) blocks its shortcut
 *   for as long as it lasts: maps and crew go the long way round.
 */
UCLASS()
class PASSAGESSHORTCUTSBRIDGE_API UPassagesShortcutsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandlePassageChanged(APassageBase* Passage);

	UFUNCTION()
	void HandleShortcutUnlocked(FGameplayTag ShortcutTag);

	UFUNCTION()
	void SyncPassagesWithShortcuts();

	UFUNCTION()
	void HandleGameLoaded(const FString& SlotName, bool bSuccess);

	/** A save is being restored: passages and shortcuts come back one after the other, wait for the end. */
	bool IsLoading() const;

	/** Tells the shortcuts which of them cannot be used now. */
	void RefreshBlocks();

	/** Shortcuts blocked at the last RefreshBlocks. */
	FGameplayTagContainer Blocked;

	TWeakObjectPtr<USaveFrameworkSubsystem> Saves;
	TWeakObjectPtr<UPassageSubsystem> Passages;
	TWeakObjectPtr<UShortcutSubsystem> Shortcuts;
	bool bSyncing = false;
};
