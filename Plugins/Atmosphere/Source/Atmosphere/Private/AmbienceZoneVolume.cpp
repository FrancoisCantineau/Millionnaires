#include "AmbienceZoneVolume.h"

#include "AmbienceDirectorSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

AAmbienceZoneVolume::AAmbienceZoneVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->SetBoxExtent(FVector(500.f, 500.f, 200.f));
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->SetCanEverAffectNavigation(false);
	Bounds->ShapeColor = FColor(90, 160, 255);
	Bounds->SetHiddenInGame(true);
	RootComponent = Bounds;
}

void AAmbienceZoneVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UAmbienceDirectorSubsystem* Director = GetWorld() ? GetWorld()->GetSubsystem<UAmbienceDirectorSubsystem>() : nullptr)
	{
		Director->RegisterVolume(this);
	}
}

void AAmbienceZoneVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAmbienceDirectorSubsystem* Director = GetWorld() ? GetWorld()->GetSubsystem<UAmbienceDirectorSubsystem>() : nullptr)
	{
		Director->UnregisterVolume(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool AAmbienceZoneVolume::ContainsLocation(const FVector& Location) const
{
	if (!Bounds)
	{
		return false;
	}
	const FVector Local = Bounds->GetComponentTransform().InverseTransformPosition(Location);
	const FVector Extent = Bounds->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

float AAmbienceZoneVolume::GetBoxVolume() const
{
	if (!Bounds)
	{
		return 0.f;
	}
	const FVector Extent = Bounds->GetScaledBoxExtent();
	return 8.f * Extent.X * Extent.Y * Extent.Z;
}
