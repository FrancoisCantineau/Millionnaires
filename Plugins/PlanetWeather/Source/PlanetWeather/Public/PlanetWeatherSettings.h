#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PlanetWeatherSettings.generated.h"

class UPlanetWeatherEventDefinition;
class UMaterialInterface;
class UMaterialParameterCollection;

/** Project Settings > Game > Planet Weather. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Planet Weather"))
class PLANETWEATHER_API UPlanetWeatherSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Random weather on. Off = only ForceEvent / weather.force. */
	UPROPERTY(Config, EditAnywhere, Category = "Random")
	bool bEnabled = true;

	/** Events picked at random (weighted, MinDay, cooldown). */
	UPROPERTY(Config, EditAnywhere, Category = "Random")
	TArray<TSoftObjectPtr<UPlanetWeatherEventDefinition>> Events;

	/** Game hours before the first random forecast of a new game. */
	UPROPERTY(Config, EditAnywhere, Category = "Random", meta = (ClampMin = "0.0"))
	float FirstEventAfterHours = 3.f;

	/** Game hours between two random forecasts (random in [X, Y]), counted from the forecast. */
	UPROPERTY(Config, EditAnywhere, Category = "Random")
	FVector2D IntervalHours = FVector2D(8.f, 16.f);

	/** Events forecast or running at once (random ones; forced events ignore it). */
	UPROPERTY(Config, EditAnywhere, Category = "Random", meta = (ClampMin = "1"))
	int32 MaxSimultaneousEvents = 1;

	/** Material of the shell drawn around the planet (see the README for its parameters).
	 *  Made by Content/Python/planet_weather_setup.py in Millionnaires. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TSoftObjectPtr<UMaterialInterface> ShellMaterial;

	/** Optional: global parameters the rig writes every frame for any material (windows, screens):
	 *  scalars WeatherInterference, WeatherLightningFlash, WeatherDarkness, WeatherStorm, WeatherAurora,
	 *  WeatherSunFlare. Missing parameters are skipped. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TSoftObjectPtr<UMaterialParameterCollection> GlobalParameters;

	/** Bus event used for announcements (Payload = sound). Empty = no announcement. */
	UPROPERTY(Config, EditAnywhere, Category = "Announcements")
	FName IntercomEventTag = TEXT("Event.Intercom.Broadcast");

	/** Interference bursts last this long at full strength (real seconds, random in [X, Y]). */
	UPROPERTY(Config, EditAnywhere, Category = "Effects")
	FVector2D GlitchDurationSeconds = FVector2D(0.3f, 1.6f);
};
