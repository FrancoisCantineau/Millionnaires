#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherAtmosphereBridge.generated.h"

/**
 * Weather -> fear: the Dread and Darkness channels are a lasting tension source (key
 * "PlanetWeather"), an event starting and strong strikes add a jolt.
 * Tuning in DefaultGame.ini, section [/Script/PlanetWeatherAtmosphereBridge.PlanetWeatherAtmosphereBridge].
 */
UCLASS(Config = Game)
class PLANETWEATHERATMOSPHEREBRIDGE_API UPlanetWeatherAtmosphereBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Lasting tension at full Dread. */
	UPROPERTY(Config)
	float DreadTension = 0.2f;

	/** Lasting tension at full Darkness. */
	UPROPERTY(Config)
	float DarknessTension = 0.1f;

	/** Jolt when an event starts. */
	UPROPERTY(Config)
	float StartImpulse = 0.12f;

	/** Jolt of a full-strength strike (only strikes above StrikeThreshold). */
	UPROPERTY(Config)
	float StrikeImpulse = 0.08f;

	UPROPERTY(Config)
	float StrikeThreshold = 0.7f;

private:
	void Refresh();

	UFUNCTION()
	void HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase);

	UFUNCTION()
	void HandleStrike(const FPlanetWeatherStrike& Strike);

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
	FTimerHandle RefreshTimer;
};
