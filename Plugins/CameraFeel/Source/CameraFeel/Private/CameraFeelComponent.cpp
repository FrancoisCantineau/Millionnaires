#include "CameraFeelComponent.h"
#include "CameraFeelLog.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UCameraFeelComponent::UCameraFeelComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After movement, so the bob follows this frame's velocity.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UCameraFeelComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!Camera)
	{
		Camera = GetOwner()->FindComponentByClass<UCameraComponent>();
	}
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Movement = Character->GetCharacterMovement();
	}

	if (!Camera)
	{
		UE_LOG(LogCameraFeel, Warning, TEXT("[CameraFeel] '%s' has no camera: component disabled."), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
	}
}

void UCameraFeelComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearOffsets();
	Super::EndPlay(EndPlayReason);
}

void UCameraFeelComponent::SetTargetCamera(UCameraComponent* InCamera)
{
	ClearOffsets();
	Camera = InCamera;
	SetComponentTickEnabled(Camera != nullptr);
}

void UCameraFeelComponent::SetSprintOverride(bool bOverride, bool bInSprinting)
{
	bSprintOverridden = bOverride;
	bSprintOverrideValue = bInSprinting;
}

void UCameraFeelComponent::SetCameraFeelEnabled(bool bInEnabled)
{
	bEnabled = bInEnabled;
	if (!bEnabled)
	{
		ClearOffsets();
	}
}

void UCameraFeelComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bEnabled || !Camera)
	{
		return;
	}

	UpdateSprintState();
	UpdateBreathing(DeltaTime);
	UpdateHeadBob(DeltaTime);
	UpdateFOV(DeltaTime);
	ApplyOffsets();
}

void UCameraFeelComponent::UpdateSprintState()
{
	if (bSprintOverridden)
	{
		bSprinting = bSprintOverrideValue;
		return;
	}

	bSprinting = Movement
		&& Movement->IsMovingOnGround()
		&& Movement->Velocity.Size2D() >= SprintSpeedThreshold;
}

void UCameraFeelComponent::UpdateHeadBob(float DeltaSeconds)
{
	const bool bMoving = Movement
		&& Movement->IsMovingOnGround()
		&& Movement->Velocity.SizeSquared2D() > 25.0f;

	HeadBobAlpha = FMath::FInterpTo(HeadBobAlpha, bMoving ? 1.0f : 0.0f, DeltaSeconds, HeadBobInterpSpeed);

	if (HeadBobAlpha < 0.001f)
	{
		HeadBobTime = 0.0f;
		BobTranslation = FVector::ZeroVector;
		BobRotation = FMath::RInterpTo(BobRotation, FRotator::ZeroRotator, DeltaSeconds, HeadBobRotationInterpSpeed);
		return;
	}

	HeadBobTime += DeltaSeconds * UE_TWO_PI * HeadBobFrequency * (bSprinting ? HeadBobSprintFrequencyMultiplier : 1.0f);
	// Wrap on the full lateral period (4*PI) to keep float precision over long sessions.
	HeadBobTime = FMath::Fmod(HeadBobTime, 2.0f * UE_TWO_PI);

	const float TargetAmpV = HeadBobAmplitudeV * (bSprinting ? HeadBobSprintVerticalMultiplier : 1.0f);
	const float TargetAmpH = HeadBobAmplitudeH * (bSprinting ? HeadBobSprintLateralMultiplier : 1.0f);
	CurrentHeadBobAmplitudeV = FMath::FInterpTo(CurrentHeadBobAmplitudeV, TargetAmpV, DeltaSeconds, HeadBobInterpSpeed);
	CurrentHeadBobAmplitudeH = FMath::FInterpTo(CurrentHeadBobAmplitudeH, TargetAmpH, DeltaSeconds, HeadBobInterpSpeed);

	// Sprinting uses cosine for the lateral sway so the step rhythm changes phase.
	const float HalfStep = bSprinting ? FMath::Cos(HeadBobTime * 0.5f) : FMath::Sin(HeadBobTime * 0.5f);

	const float BobV = FMath::Sin(HeadBobTime) * CurrentHeadBobAmplitudeV * HeadBobAlpha;
	const float BobH = HalfStep * CurrentHeadBobAmplitudeH * HeadBobAlpha;
	const float BobFwd = FMath::Sin(HeadBobTime * 2.0f) * (bSprinting ? 0.3f : 0.15f) * HeadBobAlpha;
	BobTranslation = FVector(BobFwd, BobH, BobV);

	const float RollAmp = HeadBobRollAmplitude * (bSprinting ? HeadBobSprintLateralMultiplier : 1.0f);
	const float TargetRoll = HalfStep * RollAmp * HeadBobAlpha;
	const float TargetPitch = -FMath::Abs(FMath::Sin(HeadBobTime)) * HeadBobPitchAmplitude * HeadBobAlpha;

	BobRotation = FMath::RInterpTo(BobRotation, FRotator(TargetPitch, 0.f, TargetRoll), DeltaSeconds, HeadBobRotationInterpSpeed);
}

void UCameraFeelComponent::UpdateBreathing(float DeltaSeconds)
{
	// Breathing fades in when the head bob fades out (idle), and comes back strongly after a sprint.
	BreathingAlpha = FMath::FInterpTo(BreathingAlpha, 1.0f - HeadBobAlpha, DeltaSeconds, BreathingInterpSpeed);
	SprintBreathAlpha = FMath::FInterpTo(SprintBreathAlpha, bSprinting ? 1.0f : 0.0f, DeltaSeconds, BreathingInterpSpeed);

	const float ActiveAlpha = FMath::Max(BreathingAlpha, SprintBreathAlpha);
	if (ActiveAlpha < 0.001f)
	{
		BreathTranslation = FVector::ZeroVector;
		return;
	}

	const float TargetFreq = BreathingFrequency * (bSprinting ? BreathingSprintFrequencyMultiplier : 1.0f);
	const float TargetAmpV = BreathingAmplitudeV * (bSprinting ? BreathingSprintAmplitudeMultiplier : 1.0f);
	CurrentBreathingFrequency = FMath::FInterpTo(CurrentBreathingFrequency, TargetFreq, DeltaSeconds, BreathingInterpSpeed);
	CurrentBreathingAmplitudeV = FMath::FInterpTo(CurrentBreathingAmplitudeV, TargetAmpV, DeltaSeconds, BreathingInterpSpeed);

	BreathingTime += DeltaSeconds * CurrentBreathingFrequency;

	const float SwayV = FMath::Sin(BreathingTime) * CurrentBreathingAmplitudeV * ActiveAlpha;
	const float SwayFwd = FMath::Sin(BreathingTime * 2.0f) * (bSprinting ? 0.3f : 0.15f) * ActiveAlpha;
	BreathTranslation = FVector(SwayFwd, 0.f, SwayV);
}

void UCameraFeelComponent::UpdateFOV(float DeltaSeconds)
{
	CurrentFOVOffset = FMath::FInterpTo(CurrentFOVOffset, bSprinting ? SprintFOVOffset : 0.0f, DeltaSeconds, FOVInterpSpeed);
}

void UCameraFeelComponent::ApplyOffsets()
{
	const FTransform Offset(BobRotation, BobTranslation + BreathTranslation);
	Camera->ClearAdditiveOffset();
	Camera->AddAdditiveOffset(Offset, CurrentFOVOffset);
}

void UCameraFeelComponent::ClearOffsets()
{
	if (Camera)
	{
		Camera->ClearAdditiveOffset();
	}
}
