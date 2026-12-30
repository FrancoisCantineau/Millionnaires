#include "NoiseSurfaceVolume.h"

#include "Components/BoxComponent.h"
#include "StealthSubsystem.h"

ANoiseSurfaceVolume::ANoiseSurfaceVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(150.f, 150.f, 120.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(255, 170, 60);
	RootComponent = Box;

	SetCanBeDamaged(false);
}

void ANoiseSurfaceVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(this))
	{
		Stealth->RegisterSurface(this);
	}
}

void ANoiseSurfaceVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(this))
	{
		Stealth->UnregisterSurface(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ANoiseSurfaceVolume::ContainsLocation(const FVector& WorldLocation) const
{
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(WorldLocation).GetAbs();
	const FVector Extent = Box->GetUnscaledBoxExtent();
	return Local.X <= Extent.X && Local.Y <= Extent.Y && Local.Z <= Extent.Z;
}
