#pragma once

#include "CoreMinimal.h"
#include "OnboardingCondition.h"
#include "OnboardingCondition_PlayerInDarkness.generated.h"

/**
 * The player stands in the dark. Measured at the player's head by LightSense, ignoring the
 * player's own lights (a flashlight on does not make the place lit): the moment for the flashlight
 * lesson, and it stays true while the lamp is on.
 */
UCLASS(meta = (DisplayName = "Player In Darkness"))
class ONBOARDINGLIGHTSENSEBRIDGE_API UOnboardingCondition_PlayerInDarkness : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	/** Lux. Negative = LightSense's dark threshold (Project Settings). */
	UPROPERTY(EditAnywhere, Category = "Condition")
	float Threshold = -1.f;

	/** Height of the sample above the pawn's origin (the eyes). */
	UPROPERTY(EditAnywhere, Category = "Condition", meta = (Units = "cm"))
	float SampleHeight = 60.f;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
};
