#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CameraFeelComponent.generated.h"

class UCameraComponent;
class UCharacterMovementComponent;

/**
 * First-person camera feel, ported from the "movement" branch (APlayerCharacter, commit a6a759fa):
 * procedural head bob, idle/sprint breathing sway, sprint FOV.
 *
 * Add it to a Character in Blueprint. It finds the first UCameraComponent of the owner
 * (or use SetTargetCamera). Everything goes through the camera's additive offset
 * (UCameraComponent::AddAdditiveOffset), in camera space and after the control rotation,
 * so it stacks on top of crouch / context camera and works with bUsePawnControlRotation.
 * Note: this component owns the camera's additive offset (it clears it every frame).
 *
 * Sprint is detected from ground speed (SprintSpeedThreshold) so the component needs nothing
 * from the game. Call SetSprintOverride to drive it explicitly instead.
 */
UCLASS(ClassGroup = (Camera), meta = (BlueprintSpawnableComponent, DisplayName = "Camera Feel"))
class CAMERAFEEL_API UCameraFeelComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCameraFeelComponent();

	UFUNCTION(BlueprintCallable, Category = "Camera Feel")
	void SetTargetCamera(UCameraComponent* InCamera);

	/** Forces the sprint state (bOverride = false goes back to speed detection). */
	UFUNCTION(BlueprintCallable, Category = "Camera Feel")
	void SetSprintOverride(bool bOverride, bool bSprinting);

	/** Turns the whole effect on/off (offsets are removed when off). */
	UFUNCTION(BlueprintCallable, Category = "Camera Feel")
	void SetCameraFeelEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Camera Feel")
	bool IsSprinting() const { return bSprinting; }

	/** Ground speed (cm/s) above which the owner counts as sprinting. Must sit between walk and run
	 *  speeds (DA_PlayerSpeed: walk 400, run 650); at 400 plain walking counted as a sprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel", meta = (ClampMin = "0.0"))
	float SprintSpeedThreshold = 550.0f;

	// ---- Head bob ----
	/** Steps per second while walking (one vertical dip per step, one sideways sway per two steps). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.0", UIMax = "10.0"))
	float HeadBobFrequency = 1.8f;

	/** Centimetres. Keep small: this moves the real view, not just the arms. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.0", UIMax = "5.0"))
	float HeadBobAmplitudeV = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.0", UIMax = "10.0"))
	float HeadBobAmplitudeH = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "1.0", UIMax = "3.0"))
	float HeadBobSprintFrequencyMultiplier = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "1.0", UIMax = "10.0"))
	float HeadBobSprintVerticalMultiplier = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "1.0", UIMax = "8.0"))
	float HeadBobSprintLateralMultiplier = 1.6f;

	/** Degrees */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.0", UIMax = "15.0"))
	float HeadBobRollAmplitude = 0.35f;

	/** Degrees */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.0", UIMax = "5.0"))
	float HeadBobPitchAmplitude = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.1", UIMax = "30.0"))
	float HeadBobRotationInterpSpeed = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|HeadBob", meta = (ClampMin = "0.1", UIMax = "20.0"))
	float HeadBobInterpSpeed = 4.0f;

	// ---- Breathing ----
	/** Radians per second (1.6 = one breath every ~4 s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|Breathing", meta = (ClampMin = "0.0", UIMax = "5.0"))
	float BreathingFrequency = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|Breathing", meta = (ClampMin = "0.0", UIMax = "5.0"))
	float BreathingAmplitudeV = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|Breathing", meta = (ClampMin = "1.0", UIMax = "8.0"))
	float BreathingSprintFrequencyMultiplier = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|Breathing", meta = (ClampMin = "1.0", UIMax = "20.0"))
	float BreathingSprintAmplitudeMultiplier = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|Breathing", meta = (ClampMin = "0.1", UIMax = "10.0"))
	float BreathingInterpSpeed = 2.0f;

	// ---- FOV ----
	/** Degrees added to the view FOV while sprinting. 0 disables.
	 *  (The old branch pushed the arms-only FOV 70 -> 85; this one widens the real view, so it is smaller.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|FOV", meta = (UIMin = "0.0", UIMax = "30.0"))
	float SprintFOVOffset = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Feel|FOV", meta = (ClampMin = "0.1", UIMax = "20.0"))
	float FOVInterpSpeed = 3.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateSprintState();
	void UpdateBreathing(float DeltaSeconds);
	void UpdateHeadBob(float DeltaSeconds);
	void UpdateFOV(float DeltaSeconds);
	void ApplyOffsets();
	void ClearOffsets();

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> Movement;

	bool bEnabled = true;
	bool bSprinting = false;
	bool bSprintOverridden = false;
	bool bSprintOverrideValue = false;

	// Head bob state
	float HeadBobTime = 0.0f;
	float HeadBobAlpha = 0.0f;
	float CurrentHeadBobAmplitudeV = 0.0f;
	float CurrentHeadBobAmplitudeH = 0.0f;
	FVector BobTranslation = FVector::ZeroVector;
	FRotator BobRotation = FRotator::ZeroRotator;

	// Breathing state
	float BreathingTime = 0.0f;
	float BreathingAlpha = 0.0f;
	float SprintBreathAlpha = 0.0f;
	float CurrentBreathingFrequency = 1.6f;
	float CurrentBreathingAmplitudeV = 0.35f;
	FVector BreathTranslation = FVector::ZeroVector;

	// FOV state
	float CurrentFOVOffset = 0.0f;
};
