#include "SpeedProfileComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputTriggers.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Sprint, "Action.Sprint");


USpeedProfileComponent::USpeedProfileComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // ticks only while blending to a new speed

	SprintInputTag = TAG_Action_Sprint;
}

void USpeedProfileComponent::BeginPlay()
{
	Super::BeginPlay();

	if (DefaultProfile.IsValid())
	{
		const float Saved = SpeedChangeTime;
		SpeedChangeTime = 0.0f; // start at the right speed
		SetSpeedProfile(DefaultProfile);
		SpeedChangeTime = Saved;
	}
}

bool USpeedProfileComponent::SetSpeedProfile(FGameplayTag ProfileTag)
{
	if (!SpeedConfig || !SpeedConfig->SpeedProfiles.Contains(ProfileTag))
	{
		return false;
	}

	CurrentProfile = ProfileTag;
	RecalculateSpeed();
	return true;
}

void USpeedProfileComponent::AddSpeedModifier(FGameplayTag ModifierTag)
{
	ActiveModifiers.Add(ModifierTag);
	RecalculateSpeed();
}

void USpeedProfileComponent::RemoveSpeedModifier(FGameplayTag ModifierTag)
{
	ActiveModifiers.Remove(ModifierTag);
	RecalculateSpeed();
}

void USpeedProfileComponent::RecalculateSpeed()
{
	const float* BaseSpeed = SpeedConfig ? SpeedConfig->SpeedProfiles.Find(CurrentProfile) : nullptr;
	if (!BaseSpeed)
	{
		return;
	}

	float FinalSpeed = *BaseSpeed;

	// Multipliers stack multiplicatively across every active modifier.
	for (const FGameplayTag& Modifier : ActiveModifiers)
	{
		if (const float* Multiplier = SpeedConfig->SpeedMultipliers.Find(Modifier))
		{
			FinalSpeed *= *Multiplier;
		}
	}

	// Caps clamp down to the strictest (lowest) active limit.
	for (const FGameplayTag& Modifier : ActiveModifiers)
	{
		if (const float* Cap = SpeedConfig->SpeedCaps.Find(Modifier))
		{
			FinalSpeed = FMath::Min(FinalSpeed, *Cap);
		}
	}

	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Movement = OwnerCharacter ? OwnerCharacter->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}

	TargetSpeed = FinalSpeed;
	if (SpeedChangeTime <= 0.0f)
	{
		ApplySpeed(TargetSpeed);
		SetComponentTickEnabled(false);
		return;
	}

	StartSpeed = Movement->MaxWalkSpeed;
	BlendElapsed = 0.0f;
	SetComponentTickEnabled(true);
}

void USpeedProfileComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	BlendElapsed += DeltaTime;
	const float Alpha = SpeedChangeTime > 0.0f ? FMath::Clamp(BlendElapsed / SpeedChangeTime, 0.0f, 1.0f) : 1.0f;
	ApplySpeed(FMath::Lerp(StartSpeed, TargetSpeed, Alpha));

	if (Alpha >= 1.0f)
	{
		SetComponentTickEnabled(false);
	}
}

void USpeedProfileComponent::ApplySpeed(float Speed)
{
	if (ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement())
		{
			Movement->MaxWalkSpeed = Speed;
		}
	}
}

void USpeedProfileComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (!SprintInputTag.IsValid() || Tag != SprintInputTag || !SprintProfile.IsValid())
	{
		return;
	}

	// Hold to run: the sprint input must send Completed when released (see the input data asset).
	const bool bPressed = TriggerEvent == ETriggerEvent::Started || TriggerEvent == ETriggerEvent::Triggered;
	const bool bReleased = TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled;

	if (bPressed && !bSprintHeld)
	{
		bSprintHeld = true;
		SetSpeedProfile(SprintProfile);
	}
	else if (bReleased && bSprintHeld)
	{
		bSprintHeld = false;
		if (DefaultProfile.IsValid())
		{
			SetSpeedProfile(DefaultProfile);
		}
	}
}
