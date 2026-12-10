#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LightSenseSubsystem.h"
#include "LightSenseComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLightSenseStateChanged, bool, bIsLit, float, Illuminance);

UENUM(BlueprintType)
enum class ELightSenseCombine : uint8
{
	/** The brightest sample point wins: lit as soon as any part is lit (a creature frozen by light). */
	Max,
	/** Mean of the sample points (stealth of the player). */
	Average
};

/**
 * Measures, every UpdateInterval, how much light reaches its owner and tells when it becomes lit or
 * dark (with hysteresis). Add it to any actor: a creature that freezes in the light, a player
 * whose stealth depends on darkness, a plant that needs light...
 *
 * Sample points: the owner's bounds (centre and top) and/or SampleOffsets (local space).
 * The owner and its own lights never count.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LIGHTSENSE_API ULightSenseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULightSenseComponent();

	/** Fired when the lit / dark state flips. */
	UPROPERTY(BlueprintAssignable, Category = "Light Sense")
	FOnLightSenseStateChanged OnLightStateChanged;

	/** Seconds between two measurements. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense", meta = (ClampMin = "0.0"))
	float UpdateInterval = 0.1f;

	/** Above this (lux) the owner becomes lit. Negative = project setting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense")
	float LitThreshold = -1.0f;

	/** Below this (lux) the owner becomes dark again. Negative = project setting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense")
	float DarkThreshold = -1.0f;

	/** The owner must stay under DarkThreshold this long before it counts as dark (0 = at once,
	 *  so a flickering lamp gives a dark frame). Becoming lit is always immediate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense", meta = (ClampMin = "0.0"))
	float DarkConfirmTime = 0.0f;

	/** Sample the centre and the top of the owner's bounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense|Samples")
	bool bSampleBounds = true;

	/** Extra sample points, in the owner's local space. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense|Samples")
	TArray<FVector> SampleOffsets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light Sense|Samples")
	ELightSenseCombine Combine = ELightSenseCombine::Max;

	/** Light reaching the owner at the last measurement (lux). */
	UFUNCTION(BlueprintPure, Category = "Light Sense")
	float GetIlluminance() const { return LastSample.Illuminance; }

	UFUNCTION(BlueprintPure, Category = "Light Sense")
	bool IsLit() const { return bIsLit; }

	/** Full result of the last measurement (dominant light...). */
	UFUNCTION(BlueprintPure, Category = "Light Sense")
	FLightSenseSample GetLastSample() const { return LastSample; }

	/** Measures now and updates the state (fires OnLightStateChanged if it flips). */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	void UpdateNow();

	/** Sample points in world space for the current owner transform. */
	UFUNCTION(BlueprintCallable, Category = "Light Sense")
	void GetSamplePoints(TArray<FVector>& OutPoints) const;

	/** Measures without changing the state (e.g. "would I be lit standing there?"). */
	FLightSenseSample Measure() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	float GetLitThreshold() const;
	float GetDarkThreshold() const;

	FLightSenseSample LastSample;
	bool bIsLit = false;
	float DarkTime = 0.0f;
};
