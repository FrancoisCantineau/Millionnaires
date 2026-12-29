#include "Map/Doors/ShipElevator.h"

#include "Map/Doors/ShipDoor.h"
#include "ShipWorldTags.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AShipElevator::AShipElevator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	// Nobody is put back here by a save: it will be elsewhere (see UPersistentActorComponent::MovingFloorTag).
	Tags.Add(TEXT("MovingFloor"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Cabin = CreateDefaultSubobject<USceneComponent>(TEXT("Cabin"));
	Cabin->SetupAttachment(Root);
	Cabin->SetMobility(EComponentMobility::Movable);

	CabinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabinMesh"));
	CabinMesh->SetupAttachment(Cabin);
	CabinMesh->SetMobility(EComponentMobility::Movable);

	CabinVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("CabinVolume"));
	CabinVolume->SetupAttachment(Cabin);
	CabinVolume->SetBoxExtent(FVector(170.f, 170.f, 120.f));
	CabinVolume->SetRelativeLocation(FVector(0.f, -200.f, 120.f));
	CabinVolume->SetCollisionProfileName(TEXT("Trigger"));

	TravelAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("TravelAudio"));
	TravelAudio->SetupAttachment(Cabin);
	TravelAudio->bAutoActivate = false;
}

#if WITH_EDITOR
void AShipElevator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Preview the cabin at its start stop in the editor.
	if (IsValidStop(StartStop))
	{
		Cabin->SetRelativeLocation(FVector(0.f, 0.f, Stops[StartStop].Height));
	}
}
#endif

void AShipElevator::BeginPlay()
{
	Super::BeginPlay();

	CurrentStop = IsValidStop(StartStop) ? StartStop : 0;
	if (IsValidStop(CurrentStop))
	{
		SetCabinHeight(Stops[CurrentStop].Height);
	}

	for (const FShipElevatorStop& Stop : Stops)
	{
		if (Stop.LandingDoor)
		{
			Stop.LandingDoor->bAutoOpen = false;
			Stop.LandingDoor->OnPawnApproach.AddUniqueDynamic(this, &AShipElevator::OnLandingApproach);
		}
	}

	CabinVolume->OnComponentBeginOverlap.AddDynamic(this, &AShipElevator::OnCabinBegin);
	CabinVolume->OnComponentEndOverlap.AddDynamic(this, &AShipElevator::OnCabinEnd);

	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UIncidentManager* IM = GI->GetSubsystem<UIncidentManager>())
		{
			IM->OnIncidentTriggered.AddUniqueDynamic(this, &AShipElevator::OnIncidentTriggered);
			IM->OnIncidentResolved.AddUniqueDynamic(this, &AShipElevator::OnIncidentResolved);
		}
	}
	if (IsAffectedByActiveIncident())
	{
		ApplyPowerState(true);
	}
}

void AShipElevator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UIncidentManager* IM = GI->GetSubsystem<UIncidentManager>())
		{
			IM->OnIncidentTriggered.RemoveDynamic(this, &AShipElevator::OnIncidentTriggered);
			IM->OnIncidentResolved.RemoveDynamic(this, &AShipElevator::OnIncidentResolved);
		}
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AShipElevator::SetCabinHeight(float Height)
{
	Cabin->SetRelativeLocation(FVector(0.f, 0.f, Height));
}

void AShipElevator::OpenDoorsAt(int32 StopIndex)
{
	if (IsValidStop(StopIndex) && Stops[StopIndex].LandingDoor)
	{
		Stops[StopIndex].LandingDoor->Open();
	}
}

void AShipElevator::CloseDoorsAt(int32 StopIndex)
{
	if (IsValidStop(StopIndex) && Stops[StopIndex].LandingDoor)
	{
		Stops[StopIndex].LandingDoor->Close();
	}
}

void AShipElevator::GoToStop(int32 StopIndex)
{
	RequestStop(StopIndex);
}

void AShipElevator::RequestStop(int32 StopIndex)
{
	if (!IsValidStop(StopIndex) || bPowerCut)
	{
		return;
	}
	if (!bMoving && StopIndex == CurrentStop && !GetWorldTimerManager().IsTimerActive(DepartTimer))
	{
		// Already here: just (re)open.
		OpenDoorsAt(CurrentStop);
		return;
	}
	if (StopIndex != TargetStop)
	{
		PendingCalls.AddUnique(StopIndex);
	}
	if (!bMoving && !GetWorldTimerManager().IsTimerActive(DepartTimer) && !GetWorldTimerManager().IsTimerActive(DwellTimer))
	{
		ServeNextCall();
	}
}

void AShipElevator::ServeNextCall()
{
	PendingCalls.Remove(CurrentStop);
	if (PendingCalls.Num() == 0 || bPowerCut || bMoving)
	{
		return;
	}
	TargetStop = PendingCalls[0];
	PendingCalls.RemoveAt(0);

	GetWorldTimerManager().ClearTimer(RideTimer);
	CloseDoorsAt(CurrentStop);
	GetWorldTimerManager().SetTimer(DepartTimer, this, &AShipElevator::StartTravel, FMath::Max(DoorCloseTime, 0.01f), false);
}

void AShipElevator::StartTravel()
{
	if (bPowerCut || !IsValidStop(TargetStop))
	{
		OpenDoorsAt(CurrentStop);
		TargetStop = INDEX_NONE;
		return;
	}
	TravelFrom = Cabin->GetRelativeLocation().Z;
	TravelTo = Stops[TargetStop].Height;
	TravelAlpha = 0.f;
	Direction = TravelTo >= TravelFrom ? 1 : -1;
	bMoving = true;
	SetActorTickEnabled(true);

	if (TravelLoop)
	{
		TravelAudio->SetSound(TravelLoop);
		TravelAudio->Play();
	}
	OnDeparted.Broadcast(this, CurrentStop);
}

void AShipElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bMoving)
	{
		SetActorTickEnabled(false);
		return;
	}

	const float Distance = FMath::Max(FMath::Abs(TravelTo - TravelFrom), 1.f);
	TravelAlpha = FMath::Min(1.f, TravelAlpha + DeltaSeconds * Speed / Distance);
	// Smooth start and stop.
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, TravelAlpha, 2.f);
	SetCabinHeight(FMath::Lerp(TravelFrom, TravelTo, Eased));

	if (TravelAlpha >= 1.f)
	{
		Arrive();
	}
}

void AShipElevator::Arrive()
{
	bMoving = false;
	SetActorTickEnabled(false);
	TravelAudio->Stop();

	CurrentStop = TargetStop;
	TargetStop = INDEX_NONE;
	SetCabinHeight(Stops[CurrentStop].Height);

	if (ArriveSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ArriveSound, Cabin->GetComponentLocation());
	}
	OpenDoorsAt(CurrentStop);
	OnArrived.Broadcast(this, CurrentStop);

	if (bPowerCut)
	{
		return; // Stays here, doors open, until power returns.
	}

	GetWorldTimerManager().SetTimer(DwellTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		ServeNextCall();
	}), FMath::Max(DwellTime, 0.01f), false);

	ScheduleRide();
}

int32 AShipElevator::NextShuttleStop()
{
	if (Stops.Num() < 2)
	{
		return INDEX_NONE;
	}
	int32 Next = CurrentStop + Direction;
	if (!IsValidStop(Next))
	{
		Direction = -Direction;
		Next = CurrentStop + Direction;
	}
	return IsValidStop(Next) ? Next : INDEX_NONE;
}

void AShipElevator::ScheduleRide()
{
	if (!bShuttleMode || PawnsInCabin <= 0 || bMoving || bPowerCut)
	{
		GetWorldTimerManager().ClearTimer(RideTimer);
		return;
	}
	GetWorldTimerManager().SetTimer(RideTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (PawnsInCabin > 0 && !bMoving)
		{
			GetWorldTimerManager().ClearTimer(DwellTimer);
			const int32 Next = NextShuttleStop();
			if (Next != INDEX_NONE)
			{
				PendingCalls.Remove(Next);
				PendingCalls.Insert(Next, 0);
				ServeNextCall();
			}
		}
	}), FMath::Max(RideDelay, 0.5f), false);
}

void AShipElevator::OnLandingApproach(AShipDoor* Door)
{
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		if (Stops[Index].LandingDoor == Door)
		{
			RequestStop(Index);
			return;
		}
	}
}

void AShipElevator::OnCabinBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
	if (Cast<APawn>(Other) && OtherComp == Other->GetRootComponent())
	{
		++PawnsInCabin;
		ScheduleRide();
	}
}

void AShipElevator::OnCabinEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32)
{
	if (Cast<APawn>(Other) && OtherComp == Other->GetRootComponent())
	{
		PawnsInCabin = FMath::Max(0, PawnsInCabin - 1);
		if (PawnsInCabin == 0)
		{
			GetWorldTimerManager().ClearTimer(RideTimer);
		}
	}
}

bool AShipElevator::IsAffectedByActiveIncident() const
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	const UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
	return IM && IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, ZoneType, Floor);
}

void AShipElevator::ApplyPowerState(bool bNewPowerCut)
{
	if (bNewPowerCut == bPowerCut)
	{
		return;
	}
	bPowerCut = bNewPowerCut;
	if (bPowerCut)
	{
		PendingCalls.Reset();
		GetWorldTimerManager().ClearTimer(RideTimer);
		GetWorldTimerManager().ClearTimer(DwellTimer);
		if (GetWorldTimerManager().IsTimerActive(DepartTimer))
		{
			// Not gone yet: cancel and reopen.
			GetWorldTimerManager().ClearTimer(DepartTimer);
			TargetStop = INDEX_NONE;
			OpenDoorsAt(CurrentStop);
		}
		// A moving cabin finishes its trip and stays there with the doors open (see Arrive).
	}
	else if (!bMoving)
	{
		ScheduleRide();
	}
}

void AShipElevator::OnIncidentTriggered(FShipIncident Incident)
{
	if (UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Power, ZoneType, Floor))
	{
		ApplyPowerState(true);
	}
}

void AShipElevator::OnIncidentResolved(FShipIncident Incident)
{
	if (UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Power, ZoneType, Floor)
		&& !IsAffectedByActiveIncident())
	{
		ApplyPowerState(false);
	}
}
