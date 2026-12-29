#include "HidingSpotComponent.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "StealthComponent.h"
#include "StealthSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "HidingSpot"

UHidingSpotComponent::UHidingSpotComponent()
{
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);
	InitBoxExtent(FVector(35.f, 40.f, 95.f));
	ShapeColor = FColor(90, 140, 255);
}

void UHidingSpotComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(this))
	{
		Stealth->RegisterSpot(this);
	}
}

void UHidingSpotComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The locker goes away (a level streamed out): nobody stays in it.
	if (UStealthComponent* Stealth = UStealthComponent::Find(Occupant.Get()))
	{
		Stealth->Leave();
	}
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(this))
	{
		Stealth->UnregisterSpot(this);
	}
	Super::EndPlay(EndPlayReason);
}

FTransform UHidingSpotComponent::GetViewTransform() const
{
	FTransform Eyes = View * GetComponentTransform();
	Eyes.SetScale3D(FVector::OneVector);
	return Eyes;
}

FVector UHidingSpotComponent::GetFrontLocation(float Distance) const
{
	const FTransform Eyes = GetViewTransform();
	const FVector Out = Eyes.GetRotation().GetForwardVector().GetSafeNormal2D();
	FVector Front = Eyes.GetLocation() + (Out.IsNearlyZero() ? GetForwardVector() : Out) * Distance;
	Front.Z = GetComponentLocation().Z - GetScaledBoxExtent().Z;
	return Front;
}

void UHidingSpotComponent::Interact_Implementation(AActor* Interactor)
{
	if (UStealthComponent* Stealth = UStealthComponent::Find(Interactor))
	{
		Stealth->Hide(this);
	}
}

FText UHidingSpotComponent::GetInteractionDisplayName_Implementation() const
{
	if (!IsFree())
	{
		return FText::GetEmpty();
	}
	return DisplayName.IsEmpty()
		? GameText::Get(TEXT("Stealth.Hide"), LOCTEXT("Hide", "Hide"))
		: FText::Format(GameText::Get(TEXT("Stealth.HideIn"), LOCTEXT("HideIn", "Hide: {0}")), DisplayName);
}

void UHidingSpotComponent::NotifyUsed(bool bEntered)
{
	if (USoundBase* Sound = bEntered ? EnterSound : LeaveSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetComponentLocation());
	}
	OnUsed.Broadcast(this, bEntered);
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(this))
	{
		Stealth->OnSpotUsed.Broadcast(*this, bEntered);
	}
}

#undef LOCTEXT_NAMESPACE
