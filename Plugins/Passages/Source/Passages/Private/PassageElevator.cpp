#include "PassageElevator.h"

#include "Camera/CameraShakeBase.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "PassageDoorInterface.h"
#include "PassageHandleComponent.h"
#include "PassagesTags.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "PassageElevator"

namespace PassageElevatorHandles
{
	static const FName Call(TEXT("Call"));
	static const FName Go(TEXT("Go"));
	static const FName Next(TEXT("Next"));
	static const FName Hatch(TEXT("Hatch"));
}

APassageElevator::APassageElevator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	bNeedsPower = true;
	// Nobody is put back here by a save: it will be elsewhere (see UPersistentActorComponent::MovingFloorTag).
	Tags.Add(TEXT("MovingFloor"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Cabin = CreateDefaultSubobject<USceneComponent>(TEXT("Cabin"));
	Cabin->SetupAttachment(Root);
	Cabin->SetMobility(EComponentMobility::Movable);

	CabinFloor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabinFloor"));
	CabinFloor->SetupAttachment(Cabin);
	CabinFloor->SetMobility(EComponentMobility::Movable);
	CabinFloor->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	CabinVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("CabinVolume"));
	CabinVolume->SetupAttachment(Cabin);
	CabinVolume->InitBoxExtent(FVector(100.f, 100.f, 110.f));
	CabinVolume->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	CabinVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CabinVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	CabinVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CabinVolume->SetGenerateOverlapEvents(true);
	CabinVolume->SetCanEverAffectNavigation(false);

	TravelAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("TravelAudio"));
	TravelAudio->SetupAttachment(Cabin);
	TravelAudio->bAutoActivate = false;
}

FText APassageElevator::GetDefaultPassageName() const
{
	return GameText::Get(TEXT("Elevator.DefaultName"), LOCTEXT("DefaultName", "the elevator"));
}

// --- Lifetime -----------------------------------------------------------------------------------

void APassageElevator::BeginPlay()
{
	Super::BeginPlay();

	CurrentStop = Stops.Num() > 0 ? FMath::Clamp(StartStop, 0, Stops.Num() - 1) : 0;
	if (IsValidStop(CurrentStop))
	{
		SetCabinHeight(Stops[CurrentStop].Height);
	}
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		if (Index == CurrentStop)
		{
			OpenDoorsAt(Index);
		}
		else
		{
			CloseDoorsAt(Index);
		}
	}

	CabinVolume->OnComponentBeginOverlap.AddDynamic(this, &APassageElevator::OnCabinBegin);
	CabinVolume->OnComponentEndOverlap.AddDynamic(this, &APassageElevator::OnCabinEnd);
}

#if WITH_EDITOR
void APassageElevator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Preview: the cabin sits at its start stop in the editor.
	if (Stops.Num() > 0 && Cabin)
	{
		Cabin->SetRelativeLocation(FVector(0.f, 0.f, Stops[FMath::Clamp(StartStop, 0, Stops.Num() - 1)].Height));
	}
}
#endif

// --- Requests -----------------------------------------------------------------------------------

bool APassageElevator::RequestStop(int32 StopIndex)
{
	if (!IsValidStop(StopIndex))
	{
		return false;
	}
	if (!IsPowered() || State == EPassageElevatorState::Stuck || State == EPassageElevatorState::Dropping)
	{
		Deny();
		return false;
	}

	if (StopIndex == CurrentStop && State == EPassageElevatorState::Idle)
	{
		OpenDoorsAt(StopIndex);
		return true;
	}
	if (StopIndex == TargetStop && State == EPassageElevatorState::Moving)
	{
		return true;
	}

	PendingStops.AddUnique(StopIndex);
	if (State == EPassageElevatorState::Idle)
	{
		ScheduleDeparture();
	}
	return true;
}

void APassageElevator::ScheduleDeparture()
{
	if (PendingStops.Num() == 0 || State != EPassageElevatorState::Idle)
	{
		return;
	}
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(DwellTimer);
	Timers.ClearTimer(RideTimer);
	State = EPassageElevatorState::Departing;
	CloseDoorsAt(CurrentStop);
	if (DoorCloseTime > 0.f)
	{
		Timers.SetTimer(DepartTimer, this, &APassageElevator::Depart, DoorCloseTime, false);
	}
	else
	{
		Depart();
	}
}

void APassageElevator::Depart()
{
	if (State != EPassageElevatorState::Departing)
	{
		return;
	}
	if (!IsPowered() || PendingStops.Num() == 0)
	{
		State = EPassageElevatorState::Idle;
		PendingStops.Reset();
		OpenDoorsAt(CurrentStop);
		return;
	}

	const int32 Next = PendingStops[0];
	PendingStops.RemoveAt(0);
	if (Next == CurrentStop)
	{
		State = EPassageElevatorState::Idle;
		OpenDoorsAt(CurrentStop);
		ServeNextStop();
		return;
	}
	StartTravelTo(Next);
}

void APassageElevator::StartTravelTo(int32 StopIndex)
{
	if (!IsValidStop(StopIndex))
	{
		return;
	}
	const int32 FromStop = CurrentStop;
	TargetStop = StopIndex;
	TargetHeight = Stops[StopIndex].Height;
	Direction = TargetHeight >= CabinHeight ? 1 : -1;
	CurrentSpeed = 0.f;
	State = EPassageElevatorState::Moving;
	SetActorTickEnabled(true);

	if (TravelLoop)
	{
		TravelAudio->SetSound(TravelLoop);
		TravelAudio->Play();
	}
	OnDeparted.Broadcast(this, FromStop);
	Publish(PassagesTags::Event_Passage_Ride_Started, nullptr, static_cast<float>(StopIndex));
}

// --- Movement -----------------------------------------------------------------------------------

void APassageElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (State == EPassageElevatorState::Moving)
	{
		const float Remaining = FMath::Abs(TargetHeight - CabinHeight);
		// Trapezoid profile: accelerate, cruise, brake so that the speed reaches ~0 at the stop.
		const float BrakeSpeed = FMath::Sqrt(2.f * Acceleration * Remaining);
		CurrentSpeed = FMath::Min3(CurrentSpeed + Acceleration * DeltaSeconds, Speed, FMath::Max(BrakeSpeed, 15.f));
		const float Step = CurrentSpeed * DeltaSeconds;
		if (Step >= Remaining)
		{
			SetCabinHeight(TargetHeight);
			Arrive();
		}
		else
		{
			SetCabinHeight(CabinHeight + Direction * Step);
		}
	}
	else if (State == EPassageElevatorState::Dropping)
	{
		CurrentSpeed = FMath::Min(CurrentSpeed + 980.f * DeltaSeconds, 900.f);
		const float NewHeight = CabinHeight - CurrentSpeed * DeltaSeconds;
		if (NewHeight <= TargetHeight)
		{
			SetCabinHeight(TargetHeight);
			BecomeStuck();
		}
		else
		{
			SetCabinHeight(NewHeight);
		}
	}
	else
	{
		SetActorTickEnabled(false);
	}
}

void APassageElevator::SetCabinHeight(float Height)
{
	CabinHeight = Height;
	Cabin->SetRelativeLocation(FVector(0.f, 0.f, Height));
}

void APassageElevator::Arrive()
{
	CurrentStop = TargetStop;
	TargetStop = INDEX_NONE;
	State = EPassageElevatorState::Idle;
	CurrentSpeed = 0.f;
	SetActorTickEnabled(false);
	TravelAudio->Stop();

	const FVector CabinLocation = CabinVolume->GetComponentLocation();
	PlaySoundAt(ArriveSound, CabinLocation);
	ReportNoise(CabinLocation, ArrivalNoiseLoudness, ArrivalNoiseRange, nullptr, TEXT("ElevatorBell"));
	OpenDoorsAt(CurrentStop);

	OnArrived.Broadcast(this, CurrentStop);
	Publish(PassagesTags::Event_Passage_Ride_Finished, nullptr, static_cast<float>(CurrentStop));
	ServeNextStop();
}

void APassageElevator::ServeNextStop()
{
	if (PendingStops.Num() > 0)
	{
		if (DwellTime > 0.f)
		{
			GetWorldTimerManager().SetTimer(DwellTimer, this, &APassageElevator::ScheduleDeparture, DwellTime, false);
		}
		else
		{
			ScheduleDeparture();
		}
	}
	else if (bShuttleMode && PawnsInCabin > 0)
	{
		ScheduleShuttleRide();
	}
}

// --- Power --------------------------------------------------------------------------------------

void APassageElevator::OnPowerChanged(bool bHasPower)
{
	FTimerManager& Timers = GetWorldTimerManager();
	if (!bHasPower)
	{
		Timers.ClearTimer(DepartTimer);
		Timers.ClearTimer(DwellTimer);
		Timers.ClearTimer(RideTimer);
		Timers.ClearTimer(ResumeTimer);
		PendingStops.Reset();

		if (State == EPassageElevatorState::Departing)
		{
			// Doors were closing: they stay open, nobody goes anywhere.
			State = EPassageElevatorState::Idle;
			OpenDoorsAt(CurrentStop);
		}
		else if (State == EPassageElevatorState::Moving)
		{
			switch (PowerLossBehavior)
			{
			case EPassageElevatorPowerLoss::StopAtNextFloor:
			{
				int32 Next = FindStopAhead(Direction);
				if (Next == INDEX_NONE)
				{
					Next = FindNearestStop();
				}
				if (IsValidStop(Next))
				{
					TargetStop = Next;
					TargetHeight = Stops[Next].Height;
					Direction = TargetHeight >= CabinHeight ? 1 : -1;
				}
				break;
			}
			case EPassageElevatorPowerLoss::StuckBetweenFloors:
				BecomeStuck();
				break;
			case EPassageElevatorPowerLoss::DropThenStuck:
				if (DropDistance <= 0.f)
				{
					BecomeStuck();
					break;
				}
				{
					float Lowest = CabinHeight;
					for (const FPassageElevatorStop& Stop : Stops)
					{
						Lowest = FMath::Min(Lowest, Stop.Height);
					}
					TargetHeight = FMath::Max(CabinHeight - DropDistance, Lowest);
				}
				State = EPassageElevatorState::Dropping;
				CurrentSpeed = 0.f;
				TravelAudio->Stop();
				PlaySoundAt(StuckSound, CabinVolume->GetComponentLocation());
				break;
			}
		}
	}
	else if (State == EPassageElevatorState::Stuck)
	{
		Timers.SetTimer(ResumeTimer, this, &APassageElevator::ResumeAfterPower, 1.5f, false);
	}
}

void APassageElevator::BecomeStuck()
{
	const bool bWasDropping = State == EPassageElevatorState::Dropping;
	State = EPassageElevatorState::Stuck;
	TargetStop = INDEX_NONE;
	CurrentSpeed = 0.f;
	SetActorTickEnabled(false);
	TravelAudio->Stop();
	if (!bWasDropping)
	{
		PlaySoundAt(StuckSound, CabinVolume->GetComponentLocation());
	}
	PlayShakeForRiders();

	OnStuck.Broadcast(this);
	Publish(PassagesTags::Event_Passage_Stuck, nullptr);
	NotifyChanged();

	// Power came back during the drop.
	if (IsPowered())
	{
		GetWorldTimerManager().SetTimer(ResumeTimer, this, &APassageElevator::ResumeAfterPower, 1.5f, false);
	}
}

void APassageElevator::ResumeAfterPower()
{
	if (State != EPassageElevatorState::Stuck || !IsPowered())
	{
		return;
	}
	int32 Next = FindStopAhead(Direction);
	if (Next == INDEX_NONE)
	{
		Next = FindNearestStop();
	}
	if (!IsValidStop(Next))
	{
		return;
	}
	OnUnstuck.Broadcast(this);
	State = EPassageElevatorState::Idle;
	NotifyChanged();
	StartTravelTo(Next);
}

int32 APassageElevator::FindStopAhead(int32 Dir) const
{
	int32 Best = INDEX_NONE;
	float BestDistance = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		const float Delta = (Stops[Index].Height - CabinHeight) * Dir;
		if (Delta > 1.f && Delta < BestDistance)
		{
			Best = Index;
			BestDistance = Delta;
		}
	}
	return Best;
}

int32 APassageElevator::FindNearestStop() const
{
	int32 Best = INDEX_NONE;
	float BestDistance = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		const float Distance = FMath::Abs(Stops[Index].Height - CabinHeight);
		if (Distance < BestDistance)
		{
			Best = Index;
			BestDistance = Distance;
		}
	}
	return Best;
}

// --- Riders -------------------------------------------------------------------------------------

void APassageElevator::OnCabinBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit)
{
	if (!Cast<APawn>(Other))
	{
		return;
	}
	++PawnsInCabin;
	if (bShuttleMode && State == EPassageElevatorState::Idle)
	{
		ScheduleShuttleRide();
	}
}

void APassageElevator::OnCabinEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex)
{
	if (Cast<APawn>(Other))
	{
		PawnsInCabin = FMath::Max(0, PawnsInCabin - 1);
	}
}

void APassageElevator::ScheduleShuttleRide()
{
	GetWorldTimerManager().SetTimer(RideTimer, this, &APassageElevator::ShuttleRide, RideDelay, false);
}

void APassageElevator::ShuttleRide()
{
	if (PawnsInCabin > 0 && State == EPassageElevatorState::Idle)
	{
		const int32 Next = NextShuttleStop();
		if (IsValidStop(Next))
		{
			RequestStop(Next);
		}
	}
}

int32 APassageElevator::NextShuttleStop() const
{
	// Stops are expected from the lowest to the highest: keep going the same way, then turn back.
	int32 Next = CurrentStop + Direction;
	if (!IsValidStop(Next))
	{
		Next = CurrentStop - Direction;
	}
	return IsValidStop(Next) ? Next : INDEX_NONE;
}

void APassageElevator::PlayShakeForRiders()
{
	if (!StuckCameraShake)
	{
		return;
	}
	TArray<AActor*> Riders;
	CabinVolume->GetOverlappingActors(Riders, APawn::StaticClass());
	for (AActor* Rider : Riders)
	{
		const APawn* Pawn = Cast<APawn>(Rider);
		if (APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr)
		{
			PC->ClientStartCameraShake(StuckCameraShake);
		}
	}
}

// --- Doors, hatch -------------------------------------------------------------------------------

void APassageElevator::OpenDoorsAt(int32 StopIndex)
{
	if (IsValidStop(StopIndex) && Stops[StopIndex].LandingDoor)
	{
		IPassageDoorInterface::OpenDoor(Stops[StopIndex].LandingDoor);
	}
}

void APassageElevator::CloseDoorsAt(int32 StopIndex)
{
	if (IsValidStop(StopIndex) && Stops[StopIndex].LandingDoor)
	{
		IPassageDoorInterface::CloseDoor(Stops[StopIndex].LandingDoor);
	}
}

bool APassageElevator::OpenEmergencyHatch(AActor* ByWho, bool bForce)
{
	if (!bHasEmergencyHatch || bHatchOpen || (!IsStuck() && !bForce))
	{
		return false;
	}
	bHatchOpen = true;
	PlaySoundAt(HatchSound, CabinVolume->GetComponentLocation() + FVector(0.f, 0.f, CabinVolume->GetScaledBoxExtent().Z));
	OnEmergencyHatchOpened.Broadcast(this);
	NotifyChanged();
	return true;
}

void APassageElevator::Deny()
{
	PlaySoundAt(DeniedSound, CabinVolume->GetComponentLocation());
}

// --- Handles ------------------------------------------------------------------------------------

void APassageElevator::HandleUsed(UPassageHandleComponent* Handle, AActor* User)
{
	if (!Handle)
	{
		return;
	}
	const FName Id = Handle->HandleId;
	bool bAccepted = false;
	if (Id == PassageElevatorHandles::Call || Id == PassageElevatorHandles::Go)
	{
		bAccepted = RequestStop(Handle->Index);
	}
	else if (Id == PassageElevatorHandles::Next)
	{
		const int32 Next = NextShuttleStop();
		bAccepted = IsValidStop(Next) && RequestStop(Next);
	}
	else if (Id == PassageElevatorHandles::Hatch)
	{
		OpenEmergencyHatch(User);
		return;
	}
	if (bAccepted)
	{
		PlaySoundAt(ButtonSound, Handle->GetComponentLocation());
	}
}

FText APassageElevator::GetHandlePrompt(const UPassageHandleComponent* Handle) const
{
	if (!Handle)
	{
		return FText::GetEmpty();
	}
	const FName Id = Handle->HandleId;
	const FText Name = GetPassageName();

	if (Id == PassageElevatorHandles::Hatch)
	{
		return bHasEmergencyHatch && IsStuck() && !bHatchOpen
			? GameText::Get(TEXT("Elevator.Prompt.Hatch"), LOCTEXT("Hatch", "Open the emergency hatch"))
			: FText::GetEmpty();
	}
	if (Id != PassageElevatorHandles::Call && Id != PassageElevatorHandles::Go && Id != PassageElevatorHandles::Next)
	{
		return FText::GetEmpty();
	}

	if (IsOutOfService())
	{
		return FText::Format(GameText::Get(TEXT("Elevator.Prompt.OutOfService"), LOCTEXT("OutOfService", "{0}: out of service")), Name);
	}
	if (!IsPowered())
	{
		return FText::Format(GameText::Get(TEXT("Elevator.Prompt.NoPower"), LOCTEXT("NoPower", "{0}: no power")), Name);
	}
	if (IsStuck() || State == EPassageElevatorState::Dropping)
	{
		return FText::Format(GameText::Get(TEXT("Elevator.Prompt.Stuck"), LOCTEXT("Stuck", "{0}: stuck")), Name);
	}

	auto StopName = [this](int32 Index)
	{
		if (IsValidStop(Index) && !Stops[Index].DisplayName.IsEmpty())
		{
			return Stops[Index].DisplayName;
		}
		return FText::Format(GameText::Get(TEXT("Elevator.StopName"), LOCTEXT("StopName", "floor {0}")), FText::AsNumber(Index));
	};

	if (Id == PassageElevatorHandles::Call)
	{
		if (Handle->Index == CurrentStop && State == EPassageElevatorState::Idle)
		{
			return FText::Format(GameText::Get(TEXT("Elevator.Prompt.Open"), LOCTEXT("Open", "Open {0}")), Name);
		}
		return FText::Format(GameText::Get(TEXT("Elevator.Prompt.Call"), LOCTEXT("Call", "Call {0}")), Name);
	}

	const int32 Target = Id == PassageElevatorHandles::Next ? NextShuttleStop() : Handle->Index;
	if (!IsValidStop(Target))
	{
		return FText::GetEmpty();
	}
	if (Target == CurrentStop && State == EPassageElevatorState::Idle)
	{
		return FText::Format(GameText::Get(TEXT("Elevator.Prompt.Here"), LOCTEXT("Here", "{0} (you are here)")), StopName(Target));
	}
	return FText::Format(GameText::Get(TEXT("Elevator.Prompt.Go"), LOCTEXT("Go", "Go to {0}")), StopName(Target));
}

#undef LOCTEXT_NAMESPACE
