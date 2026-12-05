#pragma once

#include "CoreMinimal.h"
#include "Consumable/ConsumableEffect.h"

#include "HungerEffect.generated.h"

/**
 * Consumable effect that restores satiety on the target's UHungerComponent.
 * Moved from the game module (CoreRedirect in DefaultEngine.ini keeps DA_Food working).
 */
UCLASS(Blueprintable, meta = (DisplayName = "Hunger Restore Effect"))
class NEEDSCONSUMABLES_API UHungerEffect : public UConsumableEffect
{
	GENERATED_BODY()

public:
	UHungerEffect();

	/** Satiety to restore */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunger", meta = (ClampMin = "0.0"))
	float HungerAmount = 30.0f;

	/** If true, HungerAmount is a percentage of max satiety instead of a flat value */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunger")
	bool bUsePercentage = false;

	virtual bool CanApplyEffect_Implementation(const FConsumableContext& Context) const override;
	virtual EConsumableResult ApplyEffect_Implementation(const FConsumableContext& Context) override;
};
