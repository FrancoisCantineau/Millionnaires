#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "OnboardingShipSettings.generated.h"

class UMissionDefinition;

/** What a scenario cue does to the ship. */
USTRUCT()
struct ONBOARDINGSHIPBRIDGE_API FOnboardingShipCue
{
	GENERATED_BODY()

	/** Cue id of the scenario (Event.Onboarding.Cue, Name). */
	UPROPERTY(EditAnywhere, Category = "Cue")
	FName Cue;

	/** Cut the power of this zone. Empty = nothing. */
	UPROPERTY(EditAnywhere, Category = "Cue", meta = (Categories = "Zone"))
	FGameplayTag CutPowerZone;

	/** The power comes back by itself after this long. 0 = a real failure: someone must repair it. */
	UPROPERTY(EditAnywhere, Category = "Cue", meta = (ClampMin = "0.0", Units = "s"))
	float CutSeconds = 0.f;

	/** Bring the power back in this zone. Empty = nothing. */
	UPROPERTY(EditAnywhere, Category = "Cue", meta = (Categories = "Zone"))
	FGameplayTag RestorePowerZone;

	/** Put this mission on the dashboard. Not needed for a mission linked to the cut above: MissionShipWorldBridge offers it. */
	UPROPERTY(EditAnywhere, Category = "Cue")
	TSoftObjectPtr<UMissionDefinition> OfferMission;
};

/** Project Settings > Game > Onboarding - Ship. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Onboarding - Ship"))
class ONBOARDINGSHIPBRIDGE_API UOnboardingShipSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Cues", meta = (TitleProperty = "Cue"))
	TArray<FOnboardingShipCue> Cues;
};
