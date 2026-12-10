#include "DeckMapTargetComponent.h"

#include "DeckMapSubsystem.h"
#include "GameFramework/Actor.h"

UDeckMapTargetComponent::UDeckMapTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	Marker.Kind = TEXT("Objective");
}

void UDeckMapTargetComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UDeckMapSubsystem* Maps = UDeckMapSubsystem::Get(this))
	{
		Maps->RegisterTarget(this);
	}
}

void UDeckMapTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UDeckMapSubsystem* Maps = UDeckMapSubsystem::Get(this))
	{
		Maps->UnregisterTarget(this);
	}
	Super::EndPlay(EndPlayReason);
}

FDeckMapMarker UDeckMapTargetComponent::MakeMarker() const
{
	FDeckMapMarker Result = Marker;
	const AActor* Owner = GetOwner();
	Result.Source = TEXT("Target");
	if (Result.Id.IsNone() && Owner)
	{
		Result.Id = Owner->GetFName();
	}
	if (Result.Label.IsEmpty() && Owner)
	{
#if WITH_EDITOR
		Result.Label = FText::FromString(Owner->GetActorLabel());
#else
		Result.Label = FText::FromName(Owner->GetFName());
#endif
	}
	if (!Result.Anchor.IsSet() && Owner)
	{
		Result.Anchor.bUseWorldLocation = true;
		Result.Anchor.WorldLocation = Owner->GetActorLocation();
	}
	return Result;
}
