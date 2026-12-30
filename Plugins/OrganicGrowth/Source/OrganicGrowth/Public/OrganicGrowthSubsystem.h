#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthSubsystem.generated.h"

class UGameClockSubsystem;
class UGameplayEventBus;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGrowthStageChanged, FGameplayTag, Area, EGrowthStage, NewStage, EGrowthStage, OldStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGrowthStepped, float, GameHours);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGrowthChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGrowthHeartChanged, FName, HeartId, bool, bAlive);

/**
 * The growth of the whole game: one level (0..1) per area, that rises with game time.
 *
 * - Hearts make their area grow. Above SpreadThreshold an area feeds its neighbours; above
 *   SelfSustainLevel it keeps growing slowly even with its hearts dead. Under it, without heart and
 *   without a growing neighbour, it withers. Each area has a stage (Spores, Creeping, Overgrown,
 *   Consumed) that placed actors read (UGrowthStageComponent).
 * - Anyone can speed an area up or slow it down with a rate multiplier under its own source name
 *   (a leak bridge, a power cut bridge, a mission): SetRateModifier / ClearRateModifiersFromSource.
 *   Multipliers are not saved: whoever sets them sets them again after a load.
 * - Fighting back: Scorch (burns the level down and stops the growth for a while), killing hearts,
 *   cutting or burning obstructions (they come back after a while if the area still has the stage).
 * - Steps on the game clock (UGameClockSubsystem, GameplayCore), so it follows pauses and jumps.
 *   The whole state is saved (SaveFramework, global record "OrganicGrowth").
 * - Event bus: Event.Growth.* (see OrganicGrowthTags.h).
 * Console: growth.list, growth.set, growth.seed, growth.scorch, growth.advance, growth.heart.kill.
 */
UCLASS()
class ORGANICGROWTH_API UOrganicGrowthSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Shortcut for C++ callers. Null outside a game. */
	static UOrganicGrowthSubsystem* Get(const UObject* WorldContextObject);

	// ---- Reading -----------------------------------------------------------------------------

	/** Level of Zone: its own area if it has one, else the closest parent area (0 if none). */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	float GetLevel(FGameplayTag Zone) const;

	/** Stage of Zone (same lookup as GetLevel). */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	EGrowthStage GetStage(FGameplayTag Zone) const;

	/** The highest level among Zone and every area inside it (a whole section on a map). */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	float GetHighestLevelWithin(FGameplayTag Zone) const;

	/** Level at which Stage starts (Project Settings). */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	static float GetStageThreshold(EGrowthStage Stage);

	/** Stage at Level (Project Settings). */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	static EGrowthStage LevelToStage(float Level);

	/** Growth.Stage.* tag of Stage. */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	static FGameplayTag StageToTag(EGrowthStage Stage);

	/** Every known area. */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	TArray<FGrowthAreaState> GetAreaStates() const;

	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	bool GetAreaState(FGameplayTag Area, FGrowthAreaState& OutState) const;

	// ---- Changing ----------------------------------------------------------------------------

	/** Sets an exact area's level (creates the area if needed). */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void SetLevel(FGameplayTag Area, float NewLevel);

	/** Adds growth to an area (spores brought by a breach, a creature, a scripted event). */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void Seed(FGameplayTag Area, float Amount = 0.05f);

	/** Burns an area back: removes Amount and stops it growing for Hours (negative = Project
	 *  Settings' ScorchHours). Fires Event.Growth.Scorched. */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth", meta = (DefaultToSelf = "Instigator"))
	void Scorch(FGameplayTag Area, float Amount, float Hours = -1.f, AActor* Instigator = nullptr);

	/** Same, pulled out by hand: no fire, so no Event.Growth.Scorched (which burns the nests of the area too). */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void Weed(FGameplayTag Area, float Amount, float Hours = -1.f);

	/** Source speeds Area up (> 1) or slows it down (< 1, 0 = stops it). Multipliers of every
	 *  source are multiplied together. */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void SetRateModifier(FGameplayTag Area, FName Source, float Multiplier);

	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void ClearRateModifier(FGameplayTag Area, FName Source);

	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void ClearRateModifiersFromSource(FName Source);

	/** Links Area to more neighbours (both ways), e.g. imported from the game's own zone list. */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void AddNeighbours(FGameplayTag Area, const FGameplayTagContainer& Neighbours);

	/** Runs the simulation for GameHours at once (debug, a long sleep without the clock). */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void Simulate(float GameHours);

	/** New game: every area back to its start level, hearts alive again, nothing cleared. */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth")
	void ResetGrowth();

	// ---- Hearts ------------------------------------------------------------------------------

	/** A heart says it exists in Area. Returns false if it already died (saved). */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth|Hearts")
	bool RegisterHeart(FName HeartId, FGameplayTag Area);

	/** Kills a heart: its area loses HeartDeathLevelDrop. False if unknown or already dead. */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth|Hearts")
	bool DestroyHeart(FName HeartId, AActor* Instigator = nullptr);

	UFUNCTION(BlueprintPure, Category = "Organic Growth|Hearts")
	bool IsHeartAlive(FName HeartId) const;

	/** Ids of the hearts still alive in Zone (and the areas inside it). */
	UFUNCTION(BlueprintPure, Category = "Organic Growth|Hearts")
	TArray<FName> GetLivingHearts(FGameplayTag Zone) const;

	// ---- Cleared objects and breaches ---------------------------------------------------------

	/** An obstruction was cut or burnt: it stays away RegrowHours game hours. */
	void NotifyCleared(FName ObjectId, float RegrowHours);

	/** True if ObjectId was cleared and should still be away. OutSecondsLeft = game seconds left. */
	bool IsCleared(FName ObjectId, double& OutSecondsLeft) const;

	/** Forgets a cleared object (it regrew). */
	void ForgetCleared(FName ObjectId);

	/** The growth ate through a panel: remembered for good. Returns false if it already was. */
	bool MarkBreachOpened(FName BreachId);

	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	bool IsBreachOpened(FName BreachId) const { return OpenedBreaches.Contains(BreachId); }

	// ---- Events ------------------------------------------------------------------------------

	/** An area reached a new stage (up or down). */
	UPROPERTY(BlueprintAssignable, Category = "Organic Growth")
	FOnGrowthStageChanged OnStageChanged;

	/** A simulation step ran (GameHours long). Levels may have moved a little. */
	UPROPERTY(BlueprintAssignable, Category = "Organic Growth")
	FOnGrowthStepped OnStepped;

	/** Any level changed (step, seed, scorch, console, load): placed growth re-reads its area. */
	UPROPERTY(BlueprintAssignable, Category = "Organic Growth")
	FOnGrowthChanged OnGrowthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Organic Growth")
	FOnGrowthHeartChanged OnHeartChanged;

	/** A save was loaded. */
	UPROPERTY(BlueprintAssignable, Category = "Organic Growth")
	FOnGrowthChanged OnGrowthRestored;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	struct FArea
	{
		float Level = 0.f;
		EGrowthStage Stage = EGrowthStage::None;
		double ScorchedUntil = 0.0;
		float RateMultiplier = 1.f;
		float MaxLevel = 1.f;
		float StartLevel = 0.f;
		FGameplayTagContainer Neighbours;
		TMap<FName, float> Modifiers;
	};

	struct FHeart
	{
		FGameplayTag Area;
		bool bDestroyed = false;
	};

	struct FCleared
	{
		double ClearedAt = 0.0;
		double RegrowAfterSeconds = 0.0;
	};

	FArea& FindOrAddArea(const FGameplayTag& Area);
	/** Lowers the level and stops the growth for Hours. Returns what was removed. */
	float CutBack(const FGameplayTag& Area, float Amount, float Hours);
	const FArea* FindAreaOrParent(const FGameplayTag& Zone) const;
	void BuildFromSettings();
	int32 CountLivingHearts(const FGameplayTag& Area) const;
	float GetCombinedMultiplier(const FArea& Area) const;
	float ComputeDeltaPerHour(const FGameplayTag& Tag, const FArea& Area, double InNow, float* OutInflow = nullptr) const;
	float GetSpreadInflowPerHour(const FArea& Area) const;

	/** Moves every area by Hours of growth, then publishes what changed. */
	void Step(float Hours);
	/** Updates the stage of Area after a level change and publishes it. */
	void UpdateStage(const FGameplayTag& Tag, FArea& Area, bool bPublish);
	void PublishStageChange(const FGameplayTag& Tag, EGrowthStage OldStage, EGrowthStage NewStage);

	void ScheduleNextStep();
	void HandleClockStep();

	UFUNCTION()
	void HandleClockRebased(double Delta);

	double Now() const;
	double HoursToSeconds(float Hours) const;
	void Publish(const FGameplayTag& EventTag, const FGameplayTag& Area, float Magnitude, AActor* Instigator = nullptr) const;

	TMap<FGameplayTag, FArea> Areas;
	TMap<FName, FHeart> Hearts;
	TMap<FName, FCleared> Cleared;
	TSet<FName> OpenedBreaches;

	TWeakObjectPtr<UGameClockSubsystem> Clock;
	int32 StepHandle = 0;
};
