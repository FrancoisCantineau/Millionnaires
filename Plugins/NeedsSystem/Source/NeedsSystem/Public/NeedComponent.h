#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Core/ISaveable.h"
#include "NeedComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNeedValueChanged, float, NewValue, float, MaxValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNeedStageChanged, FGameplayTag, NewStage, FGameplayTag, OldStage);

/** A named step of a need ("Hungry", "Starving"), reached when the gauge falls to BelowRatio or lower. */
USTRUCT(BlueprintType)
struct NEEDSSYSTEM_API FNeedStage
{
	GENERATED_BODY()

	/** Tag of the stage, usually under the need's tag (Need.Hunger.Starving). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Need")
	FGameplayTag StageTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Need")
	FText DisplayName;

	/** The stage applies when Value / Max is at or below this ratio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Need", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BelowRatio = 0.5f;
};

/** Saved value of a need. */
USTRUCT()
struct NEEDSSYSTEM_API FNeedSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	float Value = 0.f;
};

/**
 * A survival gauge (hunger, fatigue, thirst, oxygen...): Max = fine, 0 = critical.
 *
 * - It drains on the SHIP CLOCK (DecayPerGameHour), so sleeping, fainting or skipping time costs
 *   food like the time spent walking; a paused clock pauses it. Loading a save does not count as time.
 * - Stages (Hungry, Famished, Starving...) are data: OnStageChanged fires on each step and the event bus
 *   gets Event.Need.StageChanged (AdditionalTags = need tag + stage tag, Magnitude = ratio).
 * - What a stage DOES (damage, slower movement, blurry view, voice lines) is not here: bridges and
 *   Blueprints listen to the stage. Removing the plugin removes the need, nothing else breaks.
 * - Decay modifiers by source (sprinting x2, cold room x1.5, cryo pod x0) stack by multiplication.
 * - Saved with the actor (ISaveable, see Persistent Actor component in SaveFramework).
 */
UCLASS(ClassGroup = (Needs), meta = (BlueprintSpawnableComponent, DisplayName = "Need"))
class NEEDSSYSTEM_API UNeedComponent : public UActorComponent, public ISaveable
{
	GENERATED_BODY()

public:
	UNeedComponent();

	/** Which need this is (Need.Hunger). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need")
	FGameplayTag NeedTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need")
	FText DisplayName;

	/** Adds Amount (negative to remove), clamped to [0, Max]. Returns the amount really applied. */
	UFUNCTION(BlueprintCallable, Category = "Need")
	float AddValue(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Need")
	void SetValue(float NewValue);

	UFUNCTION(BlueprintPure, Category = "Need")
	float GetValue() const { return Value; }

	UFUNCTION(BlueprintPure, Category = "Need")
	float GetMaxValue() const { return MaxValue; }

	/** 0..1 */
	UFUNCTION(BlueprintPure, Category = "Need")
	float GetRatio() const { return MaxValue > 0.f ? Value / MaxValue : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Need")
	bool IsFull() const { return Value >= MaxValue; }

	/** Current stage tag, or an empty tag when the need is fine. */
	UFUNCTION(BlueprintPure, Category = "Need")
	FGameplayTag GetStage() const;

	UFUNCTION(BlueprintPure, Category = "Need")
	FText GetStageDisplayName() const;

	/** True if the current stage is StageTag or a child of it. */
	UFUNCTION(BlueprintPure, Category = "Need")
	bool IsInStage(FGameplayTag StageTag) const;

	/** Stops or resumes the decay (cutscenes, menus...). The ship clock pause also stops it. */
	UFUNCTION(BlueprintCallable, Category = "Need")
	void SetDecayPaused(bool bPaused) { bDecayPaused = bPaused; }

	/** Multiplies the decay while Source is active (replaces a modifier with the same source). 0 = frozen. */
	UFUNCTION(BlueprintCallable, Category = "Need")
	void SetDecayModifier(FName Source, float Multiplier);

	UFUNCTION(BlueprintCallable, Category = "Need")
	void RemoveDecayModifier(FName Source);

	/** Product of all modifiers. */
	UFUNCTION(BlueprintPure, Category = "Need")
	float GetDecayMultiplier() const;

	/** Units lost per game hour right now (modifiers included). */
	UFUNCTION(BlueprintPure, Category = "Need")
	float GetCurrentDecayPerGameHour() const;

	/** Game hours before reaching 0 at the current rate (-1 if not draining). */
	UFUNCTION(BlueprintPure, Category = "Need")
	float GetGameHoursUntilEmpty() const;

	UPROPERTY(BlueprintAssignable, Category = "Need")
	FOnNeedValueChanged OnValueChanged;

	UPROPERTY(BlueprintAssignable, Category = "Need")
	FOnNeedStageChanged OnStageChanged;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Called after the value changed (before the stage update). */
	virtual void HandleValueChanged() {}
	/** Called after the stage changed. */
	virtual void HandleStageChanged(FGameplayTag NewStage, FGameplayTag OldStage) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need", meta = (ClampMin = "1.0"))
	float MaxValue = 100.f;

	/** Value at BeginPlay, as a ratio of MaxValue (unless a save restored it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartingRatio = 1.f;

	/** Lost per game hour. With the default clock (30 min per day) 4 = about 25 game hours, 31 real minutes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need", meta = (ClampMin = "0.0"))
	float DecayPerGameHour = 4.f;

	/** Stages, any order. The one with the lowest BelowRatio still reached is current. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need")
	TArray<FNeedStage> Stages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need")
	bool bDecayPaused = false;

	/** Publish Event.Need.StageChanged on the gameplay event bus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Need")
	bool bPublishOnEventBus = true;

	UPROPERTY(VisibleInstanceOnly, Category = "Need")
	float Value = 0.f;

private:
	UFUNCTION()
	void HandleClockRebased(double Delta);

	void UpdateStage(bool bBroadcast);
	int32 ComputeStageIndex() const;

	int32 StageIndex = INDEX_NONE;
	double LastGameTime = -1.0;
	bool bRestoredFromSave = false;
	TMap<FName, float> DecayModifiers;
};
