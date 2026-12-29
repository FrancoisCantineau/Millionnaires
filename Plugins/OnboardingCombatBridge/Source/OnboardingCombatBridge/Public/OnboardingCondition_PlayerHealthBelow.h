#pragma once

#include "CoreMinimal.h"
#include "OnboardingCondition.h"
#include "OnboardingCondition_PlayerHealthBelow.generated.h"

/** The player is alive, with less than this share of their health. */
UCLASS(meta = (DisplayName = "Player Health Below"))
class ONBOARDINGCOMBATBRIDGE_API UOnboardingCondition_PlayerHealthBelow : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	/** 0 to 1. */
	UPROPERTY(EditAnywhere, Category = "Condition", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Share = 0.5f;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
};
