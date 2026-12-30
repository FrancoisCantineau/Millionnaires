#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "OnboardingDispatchSettings.generated.h"

/** Project Settings > Game > Onboarding - Dispatch. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Onboarding - Dispatch"))
class ONBOARDINGDISPATCHBRIDGE_API UOnboardingDispatchSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Cue id of the scenario (Event.Onboarding.Cue, Name) -> resource: a mission that brings it
	 *  back is put on the Dispatch board, so the player always has one to send. */
	UPROPERTY(Config, EditAnywhere, Category = "Cues", meta = (Categories = "Resource"))
	TMap<FName, FGameplayTag> RequestedResources;
};
