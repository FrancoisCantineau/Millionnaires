#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "LightSenseSubsystem.generated.h"

class ULightComponent;

/** Result of one light measurement at a point. */
USTRUCT(BlueprintType)
struct LIGHTSENSE_API FLightSenseSample
{
	GENERATED_BODY()

	/** Total light reaching the point, in lux (ambient included). */
	UPROPERTY(BlueprintReadOnly, Category = "Light Sense")
	float Illuminance = 0.0f;

	/** The light that contributes the most (null in the dark). */
	UPROPERTY(BlueprintReadOnly, Category = "Light Sense")
	TObjectPtr<ULightComponent> DominantLight = nullptr;

	/** Lux given by DominantLight alone. */
	UPROPERTY(BlueprintReadOnly, Category = "Light Sense")
	float DominantIlluminance = 0.0f;

	/** Number of lights that actually reach the point. */
	UPROPERTY(BlueprintReadOnly, Category = "Light Sense")
	int32 ContributingLights = 0;
};

/**
 * Answers "how much light reaches this point?" for gameplay (creatures frozen by light, stealth,
 * tension), straight from the light components of the world:
 *  - point, spot, rect and directional lights; intensity units, colour, cone, attenuation radius;
 *  - a light that is hidden, switched off, dimmed or flickering counts as it is right now, so a
 *    power cut, an emergency mode or a dying flashlight battery need no glue code;
 *  - walls block light (one trace per relevant light, strongest first, capped).
 *
 * Lights are found automatically (see ULightSenseSettings) or registered by hand.
 * It is an estimate tuned for gameplay, not the rendered image: global illumination, emissive
 * materials and shadows of thin objects are ignored.
 */
UCLASS()
class LIGHTSENSE_API ULightSenseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static ULightSenseSubsystem* Get(const UObject* WorldContextObject);

	//~ UWorldSubsystem
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Measures the light at Location. Lights owned by IgnoredActors do not count, and
	 *  IgnoredActors never block a light (pass the measuring actor itself). */
	FLightSenseSample SampleLocation(const FVector& Location, const TArray<const AActor*>& IgnoredActors) const;

	/** Blueprint version of SampleLocation. */
	UFUNCTION(BlueprintCallable, Category = "Light Sense", meta = (DisplayName = "Sample Light At"))
	FLightSenseSample SampleLightAt(FVector Location, const TArray<AActor*>& IgnoredActors) const;

	/** Lux at Location, nothing ignored. */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	float GetIlluminanceAt(FVector Location) const;

	/** True if the light at Location is under Threshold (negative = project DarkThreshold). */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	bool IsLocationDark(FVector Location, float Threshold = -1.0f) const;

	/** Lux that Light alone gives at Location, without occlusion. 0 if it cannot reach it. */
	static float ComputeUnoccludedIlluminance(const ULightComponent* Light, const FVector& Location);

	/** Adds a light by hand (it is kept until destroyed or unregistered). */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	void RegisterLight(ULightComponent* Light);

	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	void UnregisterLight(ULightComponent* Light);

	/** Scans the world for light components now (also done on a timer when auto registration is on). */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	void RescanLights();

	/** Tracked lights whose influence sphere touches the sphere (Location, Radius). Directional lights excluded. */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	void GetLocalLightsNear(FVector Location, float Radius, TArray<ULightComponent*>& OutLights) const;

	/** Number of tracked lights (debug). */
	UFUNCTION(BlueprintPure, Category = "Light Sense")
	int32 GetTrackedLightCount() const { return Lights.Num(); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool IsLightUsable(const ULightComponent* Light) const;

	/** Every tracked light: auto-registered and hand-registered. */
	TArray<TWeakObjectPtr<ULightComponent>> Lights;

	/** Hand-registered lights survive rescans even when auto registration is off. */
	TSet<TWeakObjectPtr<ULightComponent>> ManualLights;

	FTimerHandle RescanTimer;
};
