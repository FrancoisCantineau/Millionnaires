#pragma once

#include "CoreMinimal.h"
#include "HungerEffect.h"
#include "SpoiledFoodEffect.generated.h"

/**
 * Food that went bad: it fills a little now, then hunger comes back faster for a while. Eating it
 * is a choice, never a gain. Not saved: a load ends the sickness.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Spoiled Food Effect"))
class NEEDSCONSUMABLES_API USpoiledFoodEffect : public UHungerEffect
{
	GENERATED_BODY()

public:
	USpoiledFoodEffect();

	/** Hunger comes that many times faster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunger", meta = (ClampMin = "1.0"))
	float SickDecayMultiplier = 2.5f;

	/** Game hours before the stomach settles. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunger", meta = (ClampMin = "0.0"))
	float SickHours = 5.f;

	virtual EConsumableResult ApplyEffect_Implementation(const FConsumableContext& Context) override;
};
