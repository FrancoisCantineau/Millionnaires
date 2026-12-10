#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CrewMomentsSettings.generated.h"

/** Project Settings > Game > Crew Moments. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Crew Moments"))
class CREWMOMENTS_API UCrewMomentsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UCrewMomentsSettings();

	/** Silence between two lines of a scene. */
	UPROPERTY(Config, EditAnywhere, Category = "Scenes", meta = (ClampMin = "0.0"))
	float LineGapSeconds = 0.6f;

	/** A line without voice lasts MinLineSeconds + this per character. */
	UPROPERTY(Config, EditAnywhere, Category = "Scenes", meta = (ClampMin = "0.0"))
	float SecondsPerCharacter = 0.045f;

	UPROPERTY(Config, EditAnywhere, Category = "Scenes", meta = (ClampMin = "0.5"))
	float MinLineSeconds = 1.8f;

	/** Subtitles as on-screen debug text until a widget listens to ACrewMomentSpot::OnLineSpoken. */
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bDebugSubtitles = true;
};
