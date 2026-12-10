// NoiseEmitterComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NoiseEmitterComponent.generated.h"

/**
 * Makes its owner audible to AI hearing (AIPerception hearing sense): footsteps whose loudness
 * follows the movement speed (sprinting is loud, crouch-walking is almost silent), landings, and
 * any noise reported from Blueprint (door slammed, item dropped, gunshot).
 *
 * Add it to the player in Blueprint. Remove it and enemies only hear what is reported elsewhere.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ENEMYAI_API UNoiseEmitterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNoiseEmitterComponent();

	/** Seconds between two footstep noises while moving. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Footsteps", meta = (ClampMin = "0.05"))
	float StepInterval = 0.45f;

	/** No footstep noise below this speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Footsteps")
	float SilentSpeed = 160.0f;

	/** Speed (cm/s) at which footsteps reach full loudness (sprint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Footsteps")
	float LoudSpeed = 600.0f;

	/** Loudness of footsteps at LoudSpeed (1 = hearing range as configured on the listener). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Footsteps", meta = (ClampMin = "0.0"))
	float MaxStepLoudness = 1.0f;

	/** Footsteps are quieter while crouched (multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Footsteps", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrouchMultiplier = 0.25f;

	/** Max range (cm) of a footstep, 0 = listener's hearing range. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Footsteps", meta = (ClampMin = "0.0"))
	float StepMaxRange = 1500.0f;

	/** Loudness of a landing after a fall (scaled by the fall speed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise|Landing", meta = (ClampMin = "0.0"))
	float LandingLoudness = 1.0f;

	/** Tag sent with footstep noises (listeners can filter on it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise")
	FName FootstepTag = TEXT("Footstep");

	/** Global multiplier, e.g. lowered by a "silent shoes" item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "0.0"))
	float LoudnessMultiplier = 1.0f;

	/** Reports a noise heard by AI. MaxRange 0 = listener's hearing range. */
	UFUNCTION(BlueprintCallable, Category = "Noise")
	void ReportNoise(FVector Location, float Loudness = 1.0f, float MaxRange = 0.0f, FName Tag = NAME_None);

	/** Loudness of the last footstep (0..1), for UI or debug. */
	UFUNCTION(BlueprintPure, Category = "Noise")
	float GetLastStepLoudness() const { return LastStepLoudness; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	float StepTimer = 0.0f;
	float LastStepLoudness = 0.0f;
	float LastFallSpeed = 0.0f;
};
