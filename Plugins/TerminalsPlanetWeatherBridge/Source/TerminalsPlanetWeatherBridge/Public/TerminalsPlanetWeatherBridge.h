#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimerManager.h"
#include "TerminalsPlanetWeatherBridge.generated.h"

class UPlanetWeatherSubsystem;

/**
 * Weather -> terminals. The interference channel of the planet weather (PlanetWeather.Effect.Interference)
 * lowers the signal of every terminal (garbled text, random signal loss below the threshold of
 * the Terminals settings), and each interference burst (OnGlitch) drops it for the burst duration.
 * Uses the "Weather" signal source of ATerminalActor, so ship incidents still apply on top.
 * Tuning in DefaultGame.ini, section [/Script/TerminalsPlanetWeatherBridge.TerminalsPlanetWeatherBridge].
 */
UCLASS(Config = Game)
class TERMINALSPLANETWEATHERBRIDGE_API UTerminalsPlanetWeatherBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Signal lost per unit of interference (1 = a full storm leaves no signal). */
	UPROPERTY(Config)
	float InterferenceScale = 0.6f;

	/** Signal lost during a burst, times the burst strength. */
	UPROPERTY(Config)
	float GlitchScale = 0.8f;

	/** Seconds between two updates of the terminals. */
	UPROPERTY(Config)
	float UpdateInterval = 0.5f;

private:
	UFUNCTION()
	void HandleGlitch(float Duration, float Strength);

	void Update();

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
	FTimerHandle UpdateTimer;
	float GlitchUntil = 0.f;
	float GlitchStrength = 0.f;
};
