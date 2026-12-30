#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "StealthSubsystem.generated.h"

class ANoiseSurfaceVolume;
class UHidingSpotComponent;
class UStealthComponent;
struct FGameplayNoise;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAnyHidingSpotUsed, UHidingSpotComponent& /*Spot*/, bool /*bEntered*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGatherNoiseMasking, const FVector& /*Location*/, float& /*InOutMasking*/);

/**
 * Starts by itself: gives a Stealth component to whoever the player controls, and changes noises before
 * anything hears them (noisy floors, the hum of machines covering the quiet ones).
 *
 * Console: stealth.status, stealth.carry (something to throw).
 */
UCLASS()
class STEALTH_API UStealthSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UStealthSubsystem* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** The component of the local player's pawn, if any. */
	UFUNCTION(BlueprintPure, Category = "Stealth")
	UStealthComponent* GetPlayerStealth() const;

	// ---- Hiding spots ----

	void RegisterSpot(UHidingSpotComponent* Spot);
	void UnregisterSpot(UHidingSpotComponent* Spot);

	UFUNCTION(BlueprintCallable, Category = "Stealth")
	TArray<UHidingSpotComponent*> GetSpotsNear(FVector Location, float Radius) const;

	FOnAnyHidingSpotUsed OnSpotUsed;

	// ---- Noise ----

	void RegisterSurface(ANoiseSurfaceVolume* Surface);
	void UnregisterSurface(ANoiseSurfaceVolume* Surface);

	/** Background noise at a place: raise the value to the loudness it covers. Quiet noises vanish in it, loud
	 *  ones hardly change. */
	FOnGatherNoiseMasking OnGatherMasking;

	UFUNCTION(BlueprintCallable, Category = "Stealth")
	float GetMaskingAt(FVector Location) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void EnsurePlayerComponent();
	void FilterNoise(FGameplayNoise& Noise);
	void HandleNoise(const FGameplayNoise& Noise);

	TArray<TWeakObjectPtr<UHidingSpotComponent>> Spots;
	TArray<TWeakObjectPtr<ANoiseSurfaceVolume>> Surfaces;

	FTimerHandle EnsureTimer;
	FDelegateHandle FilterHandle;
	FDelegateHandle NoiseHandle;
	double LastNoisyFloorEvent = -1.0;
};
