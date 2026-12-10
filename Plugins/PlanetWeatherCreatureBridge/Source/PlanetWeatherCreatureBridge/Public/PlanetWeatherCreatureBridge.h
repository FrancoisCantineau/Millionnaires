#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlanetWeatherCreatureBridge.generated.h"

/**
 * Weather -> creatures: while the Agitation channel is up (magnetic storm...) and while the sun is
 * hidden (Darkness), the threat director's aggression gets a boost (key "PlanetWeather").
 * Tuning in DefaultGame.ini, section [/Script/PlanetWeatherCreatureBridge.PlanetWeatherCreatureBridge].
 */
UCLASS(Config = Game)
class PLANETWEATHERCREATUREBRIDGE_API UPlanetWeatherCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Aggression added at full Agitation. */
	UPROPERTY(Config)
	float AgitationBoost = 0.35f;

	/** Aggression added at full Darkness. */
	UPROPERTY(Config)
	float DarknessBoost = 0.15f;

	UPROPERTY(Config)
	float MaxBoost = 0.45f;

private:
	void Refresh();

	FTimerHandle RefreshTimer;
};
