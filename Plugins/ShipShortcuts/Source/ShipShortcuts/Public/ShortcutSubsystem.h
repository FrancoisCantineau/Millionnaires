#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ShortcutSubsystem.generated.h"

/** What is saved: the tags of the unlocked shortcuts. */
USTRUCT()
struct SHIPSHORTCUTS_API FShortcutSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTagContainer UnlockedShortcuts;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShortcutUnlocked, FGameplayTag, ShortcutTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShortcutsRestored);

/**
 * Event bus (GameplayCore):
 * - publishes Event.Shortcut.Unlocked (shortcut tag in AdditionalTags) when one opens;
 * - listens to Event.Shortcut.UnlockRequested: any system (mission reward, orchestrator, dialogue)
 *   opens a shortcut by publishing it with the shortcut tag in AdditionalTags, without knowing this plugin.
 *
 * Remembers which shortcuts are open (Shortcut.Atrium.LadderHatch...), for the whole game and in
 * the save (SaveFramework, global record "Shortcuts"). Actors use UShortcutComponent; this
 * subsystem is only the memory.
 */
UCLASS()
class SHIPSHORTCUTS_API UShortcutSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Returns true if it was locked before. */
	UFUNCTION(BlueprintCallable, Category = "Shortcuts")
	bool UnlockShortcut(FGameplayTag ShortcutTag);

	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	bool IsShortcutUnlocked(FGameplayTag ShortcutTag) const { return Unlocked.HasTagExact(ShortcutTag); }

	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	FGameplayTagContainer GetUnlockedShortcuts() const { return Unlocked; }

	/** Debug / new game: closes every shortcut. Placed shortcuts are not closed visually. */
	UFUNCTION(BlueprintCallable, Category = "Shortcuts")
	void ResetAllShortcuts();

	UPROPERTY(BlueprintAssignable, Category = "Shortcuts")
	FOnShortcutUnlocked OnShortcutUnlocked;

	/** Fired after a save was loaded: placed shortcuts refresh their state. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcuts")
	FOnShortcutsRestored OnShortcutsRestored;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	void HandleUnlockRequested(const struct FEventContext& Context);

	FGameplayTagContainer Unlocked;
	FDelegateHandle UnlockRequestHandle;
};
