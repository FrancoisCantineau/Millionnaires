#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HungerComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSatietyChanged, float, NewSatiety, float, MaxSatiety);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStarvingChanged, bool, bIsStarving);

/**
 * Hunger as a satiety gauge: Max = full, 0 = starving.
 * Satiety goes down over time; food (see the NeedsConsumables plugin) adds satiety.
 * What starving does (damage, slower movement, sounds...) is decided by whoever listens to OnStarvingChanged,
 * so this component knows nothing about health or the rest of the game.
 */
UCLASS(ClassGroup = (Needs), meta = (BlueprintSpawnableComponent, DisplayName = "Hunger"))
class NEEDSSYSTEM_API UHungerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHungerComponent();

	/** Adds satiety (negative to remove). Clamped to [0, MaxSatiety]. Returns the amount really applied. */
	UFUNCTION(BlueprintCallable, Category = "Needs|Hunger")
	float AddSatiety(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Needs|Hunger")
	void SetSatiety(float NewSatiety);

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	float GetSatiety() const { return Satiety; }

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	float GetMaxSatiety() const { return MaxSatiety; }

	/** 0..1 */
	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	float GetSatietyRatio() const { return MaxSatiety > 0.f ? Satiety / MaxSatiety : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	bool IsFull() const { return Satiety >= MaxSatiety; }

	UFUNCTION(BlueprintPure, Category = "Needs|Hunger")
	bool IsStarving() const { return bIsStarving; }

	/** Stops or resumes the decay over time (cutscenes, menus, safe rooms...). */
	UFUNCTION(BlueprintCallable, Category = "Needs|Hunger")
	void SetDecayPaused(bool bPaused) { bDecayPaused = bPaused; }

	UPROPERTY(BlueprintAssignable, Category = "Needs|Hunger")
	FOnSatietyChanged OnSatietyChanged;

	UPROPERTY(BlueprintAssignable, Category = "Needs|Hunger")
	FOnStarvingChanged OnStarvingChanged;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs|Hunger", meta = (ClampMin = "1.0"))
	float MaxSatiety = 100.f;

	/** Satiety at BeginPlay, as a ratio of MaxSatiety. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs|Hunger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartingRatio = 1.f;

	/** Satiety lost per second. 100 / 0.05 = about 33 minutes from full to starving. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs|Hunger", meta = (ClampMin = "0.0"))
	float DecayPerSecond = 0.05f;

	/** Starving when satiety is at or below this value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs|Hunger", meta = (ClampMin = "0.0"))
	float StarvingThreshold = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs|Hunger")
	bool bDecayPaused = false;

private:
	void UpdateStarving();

	UPROPERTY(VisibleInstanceOnly, Category = "Needs|Hunger")
	float Satiety = 0.f;

	bool bIsStarving = false;
};
