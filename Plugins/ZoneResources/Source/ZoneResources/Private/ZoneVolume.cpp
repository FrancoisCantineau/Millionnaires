#include "ZoneVolume.h"

#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "ZoneResourceSubsystem.h"

AZoneVolume::AZoneVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(400.f, 400.f, 200.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(80, 200, 255);
	RootComponent = Box;

	SetCanBeDamaged(false);
	SetHidden(true);
}

bool AZoneVolume::ContainsLocation(const FVector& WorldLocation) const
{
	if (!Box)
	{
		return false;
	}
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(WorldLocation);
	const FVector Extent = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

float AZoneVolume::GetBoxVolume() const
{
	if (!Box)
	{
		return 0.f;
	}
	const FVector Size = Box->GetScaledBoxExtent() * 2.f;
	return FMath::Abs(Size.X * Size.Y * Size.Z);
}

void AZoneVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UZoneResourceSubsystem* Zones = GI->GetSubsystem<UZoneResourceSubsystem>())
		{
			Zones->RegisterZoneVolume(this);
		}
	}
}

void AZoneVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UZoneResourceSubsystem* Zones = GI->GetSubsystem<UZoneResourceSubsystem>())
		{
			Zones->UnregisterZoneVolume(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}
