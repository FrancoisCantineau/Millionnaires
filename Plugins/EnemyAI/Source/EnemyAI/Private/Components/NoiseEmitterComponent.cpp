// NoiseEmitterComponent.cpp
#include "Components/NoiseEmitterComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Perception/AISense_Hearing.h"

UNoiseEmitterComponent::UNoiseEmitterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UNoiseEmitterComponent::BeginPlay()
{
	Super::BeginPlay();
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->LandedDelegate.AddDynamic(this, &UNoiseEmitterComponent::HandleLanded);
	}
}

void UNoiseEmitterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->LandedDelegate.RemoveDynamic(this, &UNoiseEmitterComponent::HandleLanded);
	}
	Super::EndPlay(EndPlayReason);
}

void UNoiseEmitterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}

	const ACharacter* Character = Cast<ACharacter>(Pawn);
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (Movement && Movement->IsFalling())
	{
		LastFallSpeed = FMath::Max(LastFallSpeed, -static_cast<float>(Movement->Velocity.Z));
		return;
	}

	const float Speed = Pawn->GetVelocity().Size2D();
	if (Speed <= SilentSpeed)
	{
		StepTimer = 0.0f;
		LastStepLoudness = 0.0f;
		return;
	}

	StepTimer += DeltaTime;
	if (StepTimer < StepInterval)
	{
		return;
	}
	StepTimer = 0.0f;

	float Loudness = FMath::GetMappedRangeValueClamped(FVector2D(SilentSpeed, FMath::Max(LoudSpeed, SilentSpeed + 1.0f)), FVector2D(0.15f, 1.0f), Speed) * MaxStepLoudness;
	if (Character && Character->IsCrouched())
	{
		Loudness *= CrouchMultiplier;
	}
	LastStepLoudness = Loudness;
	ReportNoise(Pawn->GetActorLocation(), Loudness, StepMaxRange, FootstepTag);
}

void UNoiseEmitterComponent::HandleLanded(const FHitResult& Hit)
{
	const float Strength = FMath::GetMappedRangeValueClamped(FVector2D(300.0f, 1200.0f), FVector2D(0.3f, 1.0f), LastFallSpeed);
	LastFallSpeed = 0.0f;
	if (const AActor* Owner = GetOwner())
	{
		ReportNoise(Owner->GetActorLocation(), LandingLoudness * Strength, 0.0f, TEXT("Landing"));
	}
}

void UNoiseEmitterComponent::ReportNoise(FVector Location, float Loudness, float MaxRange, FName Tag)
{
	AActor* Owner = GetOwner();
	const float FinalLoudness = Loudness * LoudnessMultiplier;
	if (!Owner || FinalLoudness <= 0.0f)
	{
		return;
	}
	UAISense_Hearing::ReportNoiseEvent(Owner->GetWorld(), Location, FinalLoudness, Owner, MaxRange, Tag);
}
