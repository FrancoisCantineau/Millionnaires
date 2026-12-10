#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameplayTagContainer.h"
#include "ZeroGravityTypes.h"
#include "ZeroGravityVolume.generated.h"

class UPrimitiveComponent;

/** A physics body set adrift by a volume, with what to give back when gravity returns. */
USTRUCT()
struct FZeroGravityDriftingBody
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<UPrimitiveComponent> Component;

	float LinearDamping = 0.f;
	float AngularDamping = 0.f;
	bool bGravityWasEnabled = true;
};

/**
 * An area whose gravity can fail. Place it like any volume (brush) around a room, a corridor,
 * a whole zone or an elevator shaft.
 *
 * - Its state comes from UZeroGravitySubsystem (SetAreaState on its AreaTag, by incidents, scripts
 *   or the console), or from DefaultState for places that never have gravity (outside the hull).
 * - Gravity fades out over LossRampSeconds (jumps get floaty, then everything lifts) and comes back
 *   over RestoreRampSeconds (0 = at once: everything falls).
 * - Unstable: weightless and normal phases alternate at random, Event.Gravity.Warning shortly
 *   before each return so the player can grab something.
 * - While weightless, every physics-simulated body inside (props, dropped items, ragdolls) loses
 *   its gravity and gets a small random push and spin; props with a Zero Gravity Prop component
 *   start simulating first. They all fall again when gravity returns.
 * - Characters: the physics volume gravity is scaled, so a walking character jumps higher and
 *   falls slower during the fade. Floating itself is done by UZeroGravityMovementComponent.
 */
UCLASS(meta = (DisplayName = "Zero Gravity Volume"))
class ZEROGRAVITY_API AZeroGravityVolume : public APhysicsVolume
{
	GENERATED_BODY()

public:
	AZeroGravityVolume(const FObjectInitializer& ObjectInitializer);

	/** Area of this volume (e.g. Zone.Quarter.Deck2). States set on a parent tag reach it too.
	 *  Empty: only whole-world states and DefaultState reach it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity")
	FGameplayTag AreaTag;

	/** State when nothing else sets one. Off for places that never have gravity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity")
	EZeroGravityState DefaultState = EZeroGravityState::Normal;

	/** Seconds for gravity to fade out when it fails (0 = at once). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Transitions", meta = (ClampMin = "0.0"))
	float LossRampSeconds = 2.5f;

	/** Seconds for gravity to come back (0 = at once: everything in the air falls). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Transitions", meta = (ClampMin = "0.0"))
	float RestoreRampSeconds = 0.0f;

	/** Unstable: seconds without gravity (random between X and Y). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Unstable")
	FVector2D UnstableWeightlessSeconds = FVector2D(4.0f, 10.0f);

	/** Unstable: seconds with gravity back between two failures (random between X and Y). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Unstable")
	FVector2D UnstableGravitySeconds = FVector2D(2.0f, 6.0f);

	/** Unstable: Event.Gravity.Warning is published this many seconds before gravity returns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Unstable", meta = (ClampMin = "0.0"))
	float UnstableWarningSeconds = 1.2f;

	/** Drift speed given to objects when they lift off (cm/s, randomised, biased upward). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Objects", meta = (ClampMin = "0.0"))
	float ObjectDriftSpeed = 35.0f;

	/** Spin given to objects when they lift off (degrees/s, randomised). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Objects", meta = (ClampMin = "0.0"))
	float ObjectSpinSpeed = 30.0f;

	/** Linear damping of drifting objects (near 0 = they drift for a long time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Objects", meta = (ClampMin = "0.0"))
	float ObjectLinearDamping = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Objects", meta = (ClampMin = "0.0"))
	float ObjectAngularDamping = 0.05f;

	/** Seconds between two looks for new objects inside (thrown, dropped, killed) while weightless. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zero Gravity|Objects", meta = (ClampMin = "0.1"))
	float ObjectScanInterval = 0.5f;

	/** Gravity multiplier right now (1 = normal, 0 = none). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	float GetGravityScale() const { return CurrentScale; }

	/** True while bodies float here. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool IsWeightless() const { return bWeightless; }

	/** The state applied now (DefaultState combined with the subsystem's states). */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	EZeroGravityState GetState() const { return State; }

	/** True if Location is inside this volume. */
	UFUNCTION(BlueprintPure, Category = "Zero Gravity")
	bool ContainsLocation(FVector Location) const;

	/** Called by the subsystem. bInstant skips the ramps (level start, save loaded). */
	void ApplyState(EZeroGravityState NewState, bool bInstant);

	//~ APhysicsVolume
	virtual float GetGravityZ() const override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetTargetScale(float Target, float RampSeconds);
	void UpdateWeightless();
	void UpdateUnstable(double Now);
	void ScanBodies();
	void SetBodyAdrift(UPrimitiveComponent* Component);
	void ReleaseAllBodies();
	void ReleaseBody(const FZeroGravityDriftingBody& Body) const;
	void RefreshTickEnabled();

	EZeroGravityState State = EZeroGravityState::Normal;
	bool bStateApplied = false;

	float CurrentScale = 1.0f;
	float TargetScale = 1.0f;
	/** Scale change per second while ramping (0 = not ramping). */
	float RampRate = 0.0f;

	bool bWeightless = false;

	/** Unstable cycle. */
	bool bUnstableWeightlessPhase = false;
	bool bWarningSent = false;
	double NextUnstableSwitchTime = 0.0;

	double NextScanTime = 0.0;

	UPROPERTY(Transient)
	TArray<FZeroGravityDriftingBody> DriftingBodies;
};
