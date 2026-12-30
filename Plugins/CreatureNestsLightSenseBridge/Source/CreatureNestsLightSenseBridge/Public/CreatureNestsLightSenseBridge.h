#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "CreatureNestsLightSenseBridge.generated.h"

/**
 * Light -> nests: every Interval, the light reaching each loaded nest is measured with LightSense
 * (level lights, the flashlight, flares with a light component; walls block it). From its
 * definition's LightHarmLux on, the nest loses health (Nest.Damage.Light, more light hurts more,
 * up to x3) and grows at LitGrowthMultiplier. Turning the room's lights back on, or holding the
 * torch on it, is a way to fight a nest without fire.
 * Tuning in DefaultGame.ini, section [/Script/CreatureNestsLightSenseBridge.CreatureNestsLightSenseBridge].
 */
UCLASS(Config = Game)
class CREATURENESTSLIGHTSENSEBRIDGE_API UCreatureNestsLightSenseBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Real seconds between two measures. */
	UPROPERTY(Config)
	float Interval = 0.5f;

	/** Light damage multiplier cap (light / harm threshold). */
	UPROPERTY(Config)
	float MaxLightRatio = 3.f;

	/** Measured lux are multiplied by this before comparing (calibration with lightsense.Debug). */
	UPROPERTY(Config)
	float LuxScale = 1.f;

private:
	void Measure();

	FTimerHandle MeasureTimer;
	/** Nests made to grow slower last time (to give them their speed back). */
	TSet<FGuid> SlowedNests;
};
