#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ShortcutTypes.h"
#include "ShortcutSubsystem.generated.h"

class UShortcutComponent;
class UShortcutNetworkDefinition;

/** What is saved. What blocks a shortcut for now is not: whoever blocks it says so again. */
USTRUCT()
struct SHIPSHORTCUTS_API FShortcutSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTagContainer UnlockedShortcuts;

	/** Seen, still shut. */
	UPROPERTY()
	FGameplayTagContainer SpottedShortcuts;

	/** Steps done on the ones still shut (debris cleared). */
	UPROPERTY()
	TMap<FGameplayTag, int32> Steps;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShortcutUnlocked, FGameplayTag, ShortcutTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShortcutsRestored);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShortcutsChanged);
/** A placed shortcut appeared, opened or closed. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlacedShortcutChanged, UShortcutComponent*);

/**
 * The memory of the shortcuts, for the whole game and in the save (SaveFramework, global record
 * "Shortcuts"): which ones the player spotted, opened, how far the work on them went. Actors use
 * UShortcutComponent. With a UShortcutNetworkDefinition (Project Settings > Shortcuts), it also knows
 * how far a zone is with what is open now: maps, dashboards and the crew ask it through bridges.
 *
 * Event bus (GameplayCore), see ShortcutTags.h:
 * - publishes Event.Shortcut.Unlocked / Spotted / StepDone / WrongSide;
 * - listens to Event.Shortcut.UnlockRequested: any system (mission reward, orchestrator, dialogue)
 *   opens a shortcut by publishing it with the shortcut tag in AdditionalTags, without knowing this plugin.
 *
 * Console: shortcut.list, shortcut.open <tag|all>, shortcut.spot <tag|all>, shortcut.block <tag>,
 * shortcut.unblock <tag>, shortcut.way <zone>, shortcut.reset.
 */
UCLASS()
class SHIPSHORTCUTS_API UShortcutSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	static UShortcutSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- State ----

	/** Opens it for good. Returns true if it was shut before. */
	UFUNCTION(BlueprintCallable, Category = "Shortcuts")
	bool UnlockShortcut(FGameplayTag ShortcutTag, AActor* PlacedActor = nullptr, AActor* Opener = nullptr);

	/** The player knows it exists. Returns true if they did not. */
	UFUNCTION(BlueprintCallable, Category = "Shortcuts")
	bool SpotShortcut(FGameplayTag ShortcutTag, AActor* PlacedActor = nullptr);

	/** Source (a bridge) says that something is in the way of an open shortcut for now, or no longer. */
	UFUNCTION(BlueprintCallable, Category = "Shortcuts")
	void SetShortcutBlocked(FGameplayTag ShortcutTag, FName Source, bool bBlocked);

	/** Opened, whether or not something is in the way. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	bool IsShortcutUnlocked(FGameplayTag ShortcutTag) const { return Unlocked.HasTagExact(ShortcutTag); }

	/** Opened, and nothing in the way. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	bool IsShortcutUsable(FGameplayTag ShortcutTag) const;

	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	EShortcutState GetShortcutState(FGameplayTag ShortcutTag) const;

	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	FGameplayTagContainer GetUnlockedShortcuts() const { return Unlocked; }

	/** Spotted or opened: the order of the network, then the others. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	TArray<FGameplayTag> GetKnownShortcuts() const;

	/** Steps of work already done on a shortcut still shut. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	int32 GetSteps(FGameplayTag ShortcutTag) const;

	void SetSteps(FGameplayTag ShortcutTag, int32 Steps);

	/** New game, debug: forgets everything, placed shortcuts shut again. */
	UFUNCTION(BlueprintCallable, Category = "Shortcuts")
	void ResetAllShortcuts();

	// ---- Network ----

	/** Null if the project has none. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	UShortcutNetworkDefinition* GetNetwork() const;

	/** Its name in the network, else the game text Shortcut.Name.<tag>, else the end of its tag. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	FText GetShortcutName(FGameplayTag ShortcutTag) const;

	/** The way between two zones with what is open now. Zones are found through their parents too. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	FShortcutTravel GetTravel(FGameplayTag From, FGameplayTag To, bool bForCrew = false) const;

	/** Part of the usual walking time a round trip from the home zone takes now: 1 = no gain, 0.5 = twice as fast. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	float GetRoundTripRatio(FGameplayTag Zone, bool bForCrew = false) const;

	/** The spotted shortcut, still shut, that would shorten the way the most. False if none would. */
	UFUNCTION(BlueprintPure, Category = "Shortcuts")
	bool FindUsefulShut(FGameplayTag From, FGameplayTag To, FGameplayTag& OutShortcut, float& OutMinutesSaved) const;

	// ---- Placed shortcuts ----

	void RegisterPlaced(UShortcutComponent* Component);
	void UnregisterPlaced(UShortcutComponent* Component);
	TArray<UShortcutComponent*> GetPlacedShortcuts() const;

	/** Called by the components. */
	void NotifyPlacedChanged(UShortcutComponent* Component) { OnPlacedShortcutChanged.Broadcast(Component); }

	void Publish(const FGameplayTag& EventTag, const FGameplayTag& ShortcutTag, AActor* PlacedActor, AActor* Who, float Magnitude = 0.f) const;

	// ---- Events ----

	/** One opened now (never when a save is loaded). */
	UPROPERTY(BlueprintAssignable, Category = "Shortcuts")
	FOnShortcutUnlocked OnShortcutUnlocked;

	/** Everything may have changed at once: save loaded, reset. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcuts")
	FOnShortcutsRestored OnShortcutsRestored;

	/** Any change of state, the two above included: time to redraw. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcuts")
	FOnShortcutsChanged OnShortcutsChanged;

	FOnPlacedShortcutChanged OnPlacedShortcutChanged;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	void HandleUnlockRequested(const struct FEventContext& Context);

	/** Opened and not blocked. */
	FGameplayTagContainer GetUsable() const;

	FGameplayTagContainer Unlocked;
	FGameplayTagContainer Spotted;
	TMap<FGameplayTag, int32> StepsDone;
	/** Shortcut -> who blocks it now. */
	TMap<FGameplayTag, TSet<FName>> Blockers;

	TArray<TWeakObjectPtr<UShortcutComponent>> Placed;

	UPROPERTY(Transient)
	mutable TObjectPtr<UShortcutNetworkDefinition> Network;

	FDelegateHandle UnlockRequestHandle;
};
