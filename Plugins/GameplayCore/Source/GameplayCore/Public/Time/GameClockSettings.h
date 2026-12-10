#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameClockSettings.generated.h"

/** Project Settings > Game > Game Clock. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Clock"))
class GAMEPLAYCORE_API UGameClockSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGameClockSettings();


	/** Game seconds in one game day. 1800 = a day lasts 30 minutes at time scale 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Clock", meta = (ClampMin = "60.0"))
	double DayLengthSeconds = 1800.0;

	/** Hour of the first day when a new game starts (8.5 = 08:30). */
	UPROPERTY(Config, EditAnywhere, Category = "Clock", meta = (ClampMin = "0.0", ClampMax = "23.99"))
	float StartHour = 8.f;

	/** Game seconds per real second at the start of a game. */
	UPROPERTY(Config, EditAnywhere, Category = "Clock", meta = (ClampMin = "0.0"))
	float DefaultTimeScale = 1.f;

	/** Publish Event.Clock.HourChanged / DayChanged on the gameplay event bus. */
	UPROPERTY(Config, EditAnywhere, Category = "Clock")
	bool bPublishOnEventBus = true;
};
