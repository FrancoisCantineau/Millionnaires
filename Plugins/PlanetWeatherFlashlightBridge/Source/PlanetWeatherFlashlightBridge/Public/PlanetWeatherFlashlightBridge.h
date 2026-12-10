#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlanetWeatherFlashlightBridge.generated.h"

class UPlanetWeatherSubsystem;

/**
 * Weather -> flashlight: an interference burst may make the player's flashlight flicker
 * (UFlashlightEquipmentComponent::Interfere). Tuning in DefaultGame.ini, section
 * [/Script/PlanetWeatherFlashlightBridge.PlanetWeatherFlashlightBridge].
 */
UCLASS(Config = Game)
class PLANETWEATHERFLASHLIGHTBRIDGE_API UPlanetWeatherFlashlightBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Chance per burst, times its strength. */
	UPROPERTY(Config)
	float Chance = 0.5f;

	/** Flicker strength, times the burst strength. */
	UPROPERTY(Config)
	float StrengthScale = 0.8f;

private:
	UFUNCTION()
	void HandleGlitch(float Duration, float Strength);

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
};
