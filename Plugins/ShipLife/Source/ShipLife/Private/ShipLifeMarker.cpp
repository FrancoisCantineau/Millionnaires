#include "ShipLifeMarker.h"

#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "ShipLifeDirectorSubsystem.h"

AShipLifeMarker::AShipLifeMarker()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
		Sprite->bIsScreenSizeScaled = true;
	}
#endif
}

void AShipLifeMarker::BeginPlay()
{
	Super::BeginPlay();
	if (UShipLifeDirectorSubsystem* Director = GetWorld()->GetSubsystem<UShipLifeDirectorSubsystem>())
	{
		Director->RegisterMarker(this);
	}
}

void AShipLifeMarker::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UShipLifeDirectorSubsystem* Director = World->GetSubsystem<UShipLifeDirectorSubsystem>())
		{
			Director->UnregisterMarker(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

bool AShipLifeMarker::IsAvailable() const
{
	const UWorld* World = GetWorld();
	return bEnabled && World && (World->GetTimeSeconds() - LastUsedTime) >= Cooldown;
}

void AShipLifeMarker::MarkUsed()
{
	if (const UWorld* World = GetWorld())
	{
		LastUsedTime = World->GetTimeSeconds();
	}
}

void AShipLifeMarker::PlayCue(FName Cue)
{
	OnCue(Cue);
	OnCuePlayed.Broadcast(this, Cue);
}
