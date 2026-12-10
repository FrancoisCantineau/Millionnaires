#pragma once

#include "CoreMinimal.h"
#include "NeedComponent.h"
#include "HungerComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSatietyChanged, float, NewSatiety, float, MaxSatiety);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStarvingChanged, bool, bIsStarving);

/**
 * Hunger: a UNeedComponent preset (Need.Hunger) with three stages, Hungry (50%), Famished (20%)
 * and Starving (empty), plus the original satiety API so existing Blueprints keep working.
 * Food (NeedsConsumables plugin) adds satiety; what starving does is decided by bridges
 * (NeedsCombat: health loss) or Blueprints listening to OnStageChanged / OnStarvingChanged.
 */
UCLASS(ClassGroup = (Needs), meta = (BlueprintSpawnableComponent, DisplayName = "Hunger"))
class NEEDSSYSTEM_API UHungerComponent : public UNeedComponent
{
	GENERATED_BODY()

public:
	UHungerComponent();

	/** Adds satiety (negative to remove). Clamped to [0, Max]. Returns the amount really applied. */
	UFUNCTION(BlueprintCallable, Category = "Needs|Hunger")
	float AddSatiety(float Amount) { return AddValue(Amount); }

	UFUNCTION(BlueprintCallable, Category = "Needs|Hunger")
	void SetSatiety(float NewSatiety) { SetValue(NewSatiety); }

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	float GetSatiety() const { return GetValue(); }

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	float GetMaxSatiety() const { return GetMaxValue(); }

	/** 0..1 */
	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	float GetSatietyRatio() const { return GetRatio(); }

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	bool IsStarving() const { return bIsStarving; }

	UPROPERTY(BlueprintAssignable, Category = "Needs|Hunger")
	FOnSatietyChanged OnSatietyChanged;

	UPROPERTY(BlueprintAssignable, Category = "Needs|Hunger")
	FOnStarvingChanged OnStarvingChanged;

protected:
	virtual void BeginPlay() override;
	virtual void HandleValueChanged() override;

	/** Starving when satiety is at or below this value (absolute, not a ratio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs|Hunger", meta = (ClampMin = "0.0"))
	float StarvingThreshold = 0.f;

private:
	void UpdateStarving();

	bool bIsStarving = false;
};
