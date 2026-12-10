#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PassagesShortcutsBridge.generated.h"

class APassageBase;
class UPassageSubsystem;
class UShortcutSubsystem;

/**
 * PROJECT GLUE between Passages and ShipShortcuts:
 * - a hatch or chute whose LinkTag is set unlocks that shortcut when it becomes passable
 *   (grille kicked out, hatch unscrewed, chute unlocked);
 * - a shortcut unlocked anywhere else opens the passages carrying its tag, and loaded passages
 *   are brought in line with the unlocked shortcuts (level loaded, save loaded).
 * Elevators and bulkheads are never turned into shortcuts.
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

	TWeakObjectPtr<UPassageSubsystem> Passages;
	TWeakObjectPtr<UShortcutSubsystem> Shortcuts;
	bool bSyncing = false;
};
