#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "ShipLifeSettings.generated.h"

class UShipLifeEventDefinition;

/** Project Settings > Game > Ship Life. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Ship Life"))
class SHIPLIFE_API UShipLifeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Director")
	bool bEnabled = true;

	/** Events the director may pick (levels can add more with UShipLifeDirectorSubsystem::AddEvents). */
	UPROPERTY(Config, EditAnywhere, Category = "Director")
	TArray<TSoftObjectPtr<UShipLifeEventDefinition>> Events;

	/** Seconds between two random events, random in [X, Y]. */
	UPROPERTY(Config, EditAnywhere, Category = "Director")
	FVector2D Interval = FVector2D(50.f, 120.f);

	/** Quiet time after a level starts. */
	UPROPERTY(Config, EditAnywhere, Category = "Director", meta = (ClampMin = "0.0"))
	float FirstEventDelay = 25.f;

	/** No random event during an Atmosphere peak (state tag Event.Atmosphere.Peak): the fear
	 *  belongs to the threat then. Chained and manual events still play. */
	UPROPERTY(Config, EditAnywhere, Category = "Director")
	bool bQuietDuringPeak = true;

	/** No random event while the ship's state has any of these. */
	UPROPERTY(Config, EditAnywhere, Category = "Director")
	FGameplayTagContainer BlockingStateTags;

	/** Wider view cone counts as "visible" (degrees, full angle). */
	UPROPERTY(Config, EditAnywhere, Category = "Director", meta = (ClampMin = "10.0", ClampMax = "180.0"))
	float VisibleConeAngle = 90.f;
};
