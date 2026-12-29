#include "HidingSpot.h"

#include "Components/StaticMeshComponent.h"
#include "HidingSpotComponent.h"

AHidingSpot::AHidingSpot()
{
	// Only ticks while the door swings.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;

	Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Door"));
	Door->SetupAttachment(RootComponent);
	Door->SetMobility(EComponentMobility::Movable);

	Spot = CreateDefaultSubobject<UHidingSpotComponent>(TEXT("Spot"));
	Spot->SetupAttachment(RootComponent);
	Spot->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
}

void AHidingSpot::BeginPlay()
{
	DoorShut = Door->GetRelativeRotation().Quaternion();
	Spot->OnUsed.AddDynamic(this, &AHidingSpot::HandleUsed);
	Super::BeginPlay();
}

void AHidingSpot::HandleUsed(UHidingSpotComponent* /*UsedSpot*/, bool /*bEntered*/)
{
	if (Door->GetStaticMesh())
	{
		DoorTime = 0.f;
		SetActorTickEnabled(true);
	}
}

void AHidingSpot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	DoorTime += DeltaSeconds;
	const float Alpha = FMath::Clamp(DoorTime / FMath::Max(0.1f, DoorSeconds), 0.f, 1.f);
	// Open, then shut.
	const float Open = FMath::Sin(Alpha * UE_PI);
	Door->SetRelativeRotation(DoorShut * FQuat::Slerp(FQuat::Identity, DoorRotation.Quaternion(), Open));
	if (Alpha >= 1.f)
	{
		SetActorTickEnabled(false);
	}
}
