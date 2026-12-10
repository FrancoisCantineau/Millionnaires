#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "LightSenseSettings.generated.h"

/**
 * Project settings of Light Sense (Project Settings > Plugins > Light Sense).
 *
 * Illuminance values are in lux, computed from the light components themselves (their intensity
 * units are converted the way the engine does). Orders of magnitude with the ship's lamps:
 *  - a 135 cd corridor lamp 2.5 m away gives ~20 lux, a 16 cd cabin lamp 2 m away ~4 lux,
 *  - a 5000 "unitless" flashlight (= 8 cd) gives ~0.3 lux at 5 m, ~0.08 lux at 10 m,
 *  - an unlit room gives 0 (plus AmbientIlluminance).
 * Calibrate in game with the console variable lightsense.Debug 1.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Light Sense"))
class LIGHTSENSE_API ULightSenseSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	ULightSenseSettings();


	static const ULightSenseSettings* Get() { return GetDefault<ULightSenseSettings>(); }

	/** If true, every light component of the world is tracked (rescanned every RescanInterval).
	 *  If false, only lights registered by hand (ULightSenseSubsystem::RegisterLight) count. */
	UPROPERTY(Config, EditAnywhere, Category = "Registry")
	bool bAutoRegisterWorldLights = true;

	/** Seconds between two scans for new light components (spawned lamps, a flashlight created at runtime). */
	UPROPERTY(Config, EditAnywhere, Category = "Registry", meta = (ClampMin = "0.1"))
	float RescanInterval = 2.0f;

	/** A light component, or an actor, carrying this tag is never counted. */
	UPROPERTY(Config, EditAnywhere, Category = "Registry")
	FName IgnoreTag = TEXT("LightSense.Ignore");

	/** Constant light added everywhere (lux), e.g. to model a faint sky light. */
	UPROPERTY(Config, EditAnywhere, Category = "Measure", meta = (ClampMin = "0.0"))
	float AmbientIlluminance = 0.0f;

	/** Below this, a point is "dark" for IsLocationDark and as default threshold of components. */
	UPROPERTY(Config, EditAnywhere, Category = "Measure", meta = (ClampMin = "0.0"))
	float DarkThreshold = 0.1f;

	/** Above this, a point is "lit" as default threshold of components (hysteresis with DarkThreshold). */
	UPROPERTY(Config, EditAnywhere, Category = "Measure", meta = (ClampMin = "0.0"))
	float LitThreshold = 0.3f;

	/** Contributions under this (before occlusion) are ignored, to keep queries cheap. */
	UPROPERTY(Config, EditAnywhere, Category = "Measure", meta = (ClampMin = "0.0"))
	float MinContribution = 0.01f;

	/** Once this much light is confirmed, a sample stops tracing further lights. */
	UPROPERTY(Config, EditAnywhere, Category = "Measure", meta = (ClampMin = "1.0"))
	float SaturationIlluminance = 500.0f;

	/** Trace from the sample point to each light so walls and doors block it. */
	UPROPERTY(Config, EditAnywhere, Category = "Occlusion")
	bool bTraceOcclusion = true;

	UPROPERTY(Config, EditAnywhere, Category = "Occlusion")
	TEnumAsByte<ECollisionChannel> OcclusionChannel = ECC_Visibility;

	/** At most this many occlusion traces per sample (strongest lights first). The rest count as occluded. */
	UPROPERTY(Config, EditAnywhere, Category = "Occlusion", meta = (ClampMin = "1", ClampMax = "64"))
	int32 MaxTracesPerSample = 8;

	/** The trace stops this far before the light, so the lamp's own housing does not block it. */
	UPROPERTY(Config, EditAnywhere, Category = "Occlusion", meta = (ClampMin = "0.0"))
	float TraceEndOffset = 15.0f;

	/** Length of the trace toward a directional light (sun through a window). */
	UPROPERTY(Config, EditAnywhere, Category = "Occlusion", meta = (ClampMin = "100.0"))
	float DirectionalTraceLength = 100000.0f;
};
