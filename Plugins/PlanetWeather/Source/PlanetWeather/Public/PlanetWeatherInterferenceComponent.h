#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "PlanetWeatherInterferenceComponent.generated.h"

class UAudioComponent;
class UMaterialInstanceDynamic;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlanetWeatherInterferenceChanged, float, Strength);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlanetWeatherInterferenceGlitch, float, Duration, float, Strength);

/**
 * Makes an actor suffer from the weather: a screen that snows, a speaker that crackles, a terminal
 * that freezes. Add it to any actor (screen, speaker, radio, terminal).
 *  - Steady level: the Effect channel x Sensitivity, written into a scalar material parameter of
 *    the owner's meshes (MaterialParameter, only on materials that have it), a static loop's volume,
 *    and OnInterferenceChanged.
 *  - Bursts: each weather glitch may hit it (chance = strength x Sensitivity, a short random delay so
 *    the ship does not glitch in sync): the parameter jumps to 1, OnGlitch fires.
 * Blueprint side: read GetStrength / IsGlitching, or bind the delegates.
 */
UCLASS(ClassGroup = (PlanetWeather), meta = (BlueprintSpawnableComponent, DisplayName = "Weather Interference"))
class PLANETWEATHER_API UPlanetWeatherInterferenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetWeatherInterferenceComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference", meta = (Categories = "PlanetWeather.Effect"))
	FGameplayTag Effect;

	/** 0 = shielded, 1 = normal, 2 = very sensitive (an old radio). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float Sensitivity = 1.f;

	/** Scalar parameter written on the owner's mesh materials that have it. None = no material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference")
	FName MaterialParameter = TEXT("Interference");

	/** Static / hiss loop, its volume follows the level (silent when calm). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference")
	TObjectPtr<USoundBase> StaticLoop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float MaxVolume = 0.8f;

	/** Sound of a burst (a crackle, a screen pop). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference")
	TObjectPtr<USoundBase> GlitchSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interference")
	bool bReactToGlitches = true;

	/** Current level 0..1 (steady + burst). */
	UFUNCTION(BlueprintPure, Category = "Interference")
	float GetStrength() const { return Strength; }

	UFUNCTION(BlueprintPure, Category = "Interference")
	bool IsGlitching() const;

	UPROPERTY(BlueprintAssignable, Category = "Interference")
	FOnPlanetWeatherInterferenceChanged OnInterferenceChanged;

	UPROPERTY(BlueprintAssignable, Category = "Interference")
	FOnPlanetWeatherInterferenceGlitch OnGlitch;

private:
	UFUNCTION()
	void HandleGlitch(float Duration, float GlitchStrength);

	void StartGlitch(float Duration, float GlitchStrength);
	void BuildMaterials();
	void ApplyStrength();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> StaticAudio;

	float Strength = 0.f;
	float LastBroadcast = -1.f;
	double GlitchUntil = 0.0;
	float GlitchStrength = 0.f;
	FTimerHandle DelayedGlitch;
};
