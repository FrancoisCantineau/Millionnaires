#include "MissionAreaVolume.h"

#include "MissionRunSubsystem.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

AMissionAreaVolume::AMissionAreaVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(400.f, 400.f, 200.f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetGenerateOverlapEvents(true);
	Box->ShapeColor = FColor(80, 200, 255);
	Box->SetLineThickness(2.f);
	RootComponent = Box;

	SetActorHiddenInGame(true);
}

void AMissionAreaVolume::BeginPlay()
{
	Super::BeginPlay();

	Box->OnComponentBeginOverlap.AddDynamic(this, &AMissionAreaVolume::OnBoxBeginOverlap);
	Box->OnComponentEndOverlap.AddDynamic(this, &AMissionAreaVolume::OnBoxEndOverlap);

	// The player may have spawned inside (control room): don't rely on a begin overlap that already happened.
	TArray<AActor*> Overlapping;
	Box->GetOverlappingActors(Overlapping, APawn::StaticClass());
	for (const AActor* Actor : Overlapping)
	{
		if (IsLocalPlayerPawn(Actor))
		{
			SetPlayerInside(true);
			break;
		}
	}
}

void AMissionAreaVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// A streamed-out volume must not leave the player "inside" forever.
	if (bPlayerInside && EndPlayReason == EEndPlayReason::RemovedFromWorld)
	{
		SetPlayerInside(false);
	}
	Super::EndPlay(EndPlayReason);
}

void AMissionAreaVolume::OnBoxBeginOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (IsLocalPlayerPawn(OtherActor))
	{
		SetPlayerInside(true);
	}
}

void AMissionAreaVolume::OnBoxEndOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32)
{
	if (IsLocalPlayerPawn(OtherActor))
	{
		SetPlayerInside(false);
	}
}

bool AMissionAreaVolume::IsLocalPlayerPawn(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsPlayerControlled() && Pawn->IsLocallyControlled();
}

void AMissionAreaVolume::SetPlayerInside(bool bInside)
{
	if (bPlayerInside == bInside)
	{
		return;
	}
	bPlayerInside = bInside;

	UWorld* World = GetWorld();
	UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return;
	}

	if (bInside)
	{
		Missions->NotifyPlayerEnteredArea(AreaTag);
	}
	else
	{
		Missions->NotifyPlayerLeftArea(AreaTag);
	}
}
