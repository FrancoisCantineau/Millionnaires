#include "MetroServicePanelComponent.h"

#include "Components/AudioComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "MetroNetworkSubsystem.h"
#include "MetroSettings.h"
#include "MetroStation.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"
#include "SplineFollowerComponent.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "MetroServicePanel"

UMetroServicePanelComponent::UMetroServicePanelComponent()
{
	InitBoxExtent(FVector(15.f, 30.f, 25.f));
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);

	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

FName UMetroServicePanelComponent::GetTargetId() const
{
	const AActor* Owner = GetOwner();
	if (Role == EMetroPanelRole::TrainRepair)
	{
		const USplineFollowerComponent* Train = Owner ? Owner->FindComponentByClass<USplineFollowerComponent>() : nullptr;
		return Train ? Train->TrainId : NAME_None;
	}
	if (!StationId.IsNone())
	{
		return StationId;
	}
	for (const AActor* Actor = Owner; Actor; Actor = Actor->GetAttachParentActor())
	{
		if (const AMetroStation* Station = Cast<AMetroStation>(Actor))
		{
			return Station->StationId;
		}
	}
	return NAME_None;
}

void UMetroServicePanelComponent::Interact_Implementation(AActor* Interactor)
{
	if (Role == EMetroPanelRole::StationConsole)
	{
		UseConsole(Interactor);
	}
	else if (IsRepairing())
	{
		StopRepair();
	}
	else
	{
		StartRepair(Interactor);
	}
}

FText UMetroServicePanelComponent::GetInteractionDisplayName_Implementation() const
{
	const UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
	const FName Target = GetTargetId();
	if (!Metro || Target.IsNone())
	{
		return FText::GetEmpty();
	}

	if (Role == EMetroPanelRole::StationConsole)
	{
		FMetroStationStatus Status;
		if (Metro->GetStationStatus(Target, Status) && !Status.bRestored)
		{
			return GameText::Get(TEXT("Metro.Prompt.Restore"), LOCTEXT("PromptRestore", "Restart the station"));
		}
		return GameText::Get(TEXT("Metro.Prompt.Console"), LOCTEXT("PromptConsole", "Station console"));
	}

	FMetroTrainStatus Train;
	if (!Metro->GetTrainStatus(Target, Train) || !Train.bBrokenDown)
	{
		return FText::GetEmpty();
	}
	if (IsRepairing())
	{
		return GameText::Get(TEXT("Metro.Prompt.StopRepair"), LOCTEXT("PromptStopRepair", "Stop repairing"));
	}
	return FText::Format(GameText::Get(TEXT("Metro.Prompt.Repair"), LOCTEXT("PromptRepair", "Repair the train ({0}%)")),
		FText::AsNumber(FMath::RoundToInt(Train.RepairProgress01 * 100.f)));
}

void UMetroServicePanelComponent::UseConsole(AActor* Interactor)
{
	UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
	const FName Target = GetTargetId();
	FMetroStationStatus Status;
	if (!Metro || !Metro->GetStationStatus(Target, Status))
	{
		SetMessage(GameText::Get(TEXT("Metro.Restore.Unknown"), LOCTEXT("Unknown", "This console is not connected to the network.")), false);
		return;
	}

	if (!Status.bRestored)
	{
		FText Reason;
		if (Metro->RestoreStation(Target, Interactor, Reason))
		{
			SetMessage(FText::Format(GameText::Get(TEXT("Metro.Console.Restored"), LOCTEXT("Restored", "{0}: back in service.")), Status.Name), true);
		}
		else
		{
			SetMessage(Reason, false);
		}
		return;
	}

	// Already in service: what the network looks like from here (the next stop each way).
	FText State;
	switch (Status.State)
	{
	case EMetroStationState::Open: State = GameText::Get(TEXT("Metro.Console.Open"), LOCTEXT("Open", "In service")); break;
	case EMetroStationState::Dark: State = GameText::Get(TEXT("Metro.Console.Dark"), LOCTEXT("Dark", "No power")); break;
	case EMetroStationState::Closed: State = GameText::Get(TEXT("Metro.Console.Closed"), LOCTEXT("Closed", "Closed")); break;
	default: State = GameText::Get(TEXT("Metro.Console.Dormant"), LOCTEXT("Dormant", "Out of service")); break;
	}
	TArray<FText> Lines;
	Lines.Add(FText::Format(LOCTEXT("Header", "{0}: {1}"), Status.Name, State));
	for (const FMetroSegmentStatus& Segment : Metro->GetSegments())
	{
		if (Segment.StationA != Target && Segment.StationB != Target)
		{
			continue;
		}
		const FName Other = Segment.StationA == Target ? Segment.StationB : Segment.StationA;
		FText TrackState;
		switch (Segment.State)
		{
		case EMetroSegmentState::Open: TrackState = GameText::Get(TEXT("Metro.Console.TrackOpen"), LOCTEXT("TrackOpen", "open")); break;
		case EMetroSegmentState::Locked: TrackState = Segment.LockedHint.IsEmpty() ? GameText::Get(TEXT("Metro.Console.TrackLocked"), LOCTEXT("TrackLocked", "locked")) : Segment.LockedHint; break;
		case EMetroSegmentState::Damaged: TrackState = GameText::Get(TEXT("Metro.Console.TrackDamaged"), LOCTEXT("TrackDamaged", "track damaged")); break;
		default: TrackState = GameText::Get(TEXT("Metro.Console.TrackCut"), LOCTEXT("TrackCut", "interrupted")); break;
		}
		Lines.Add(FText::Format(LOCTEXT("Track", "> {0}: {1}"), Metro->GetStationName(Other), TrackState));
	}
	SetMessage(FText::Join(FText::FromString(TEXT("\n")), Lines), true);
}

void UMetroServicePanelComponent::StartRepair(AActor* Interactor)
{
	UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
	const FName Target = GetTargetId();
	if (!Metro || !Interactor || !Metro->IsTrainBrokenDown(Target))
	{
		return;
	}
	Repairer = Interactor;
	const APawn* RepairerPawn = Cast<APawn>(Interactor);
	bWorkerWasControlled = RepairerPawn && RepairerPawn->GetController();
	NoiseCountdown = 0.f;
	SetComponentTickEnabled(true);

	if (USoundBase* Loop = GetDefault<UMetroSettings>()->RepairLoopSound.LoadSynchronous())
	{
		LoopAudio = UGameplayStatics::SpawnSoundAttached(Loop, this);
	}
	FMetroTrainStatus Status;
	Metro->GetTrainStatus(Target, Status);
	OnRepairStateChanged(true, Status.RepairProgress01);
}

void UMetroServicePanelComponent::StopRepair()
{
	if (!Repairer.IsValid() && !IsComponentTickEnabled())
	{
		return;
	}
	Repairer.Reset();
	SetComponentTickEnabled(false);
	if (LoopAudio)
	{
		LoopAudio->Stop();
		LoopAudio = nullptr;
	}
	FMetroTrainStatus Status;
	const UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
	const bool bKnown = Metro && Metro->GetTrainStatus(GetTargetId(), Status);
	OnRepairStateChanged(false, bKnown && Status.bBrokenDown ? Status.RepairProgress01 : 1.f);
}

void UMetroServicePanelComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UMetroSettings* Settings = GetDefault<UMetroSettings>();
	UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
	AActor* Worker = Repairer.Get();
	const FName Target = GetTargetId();
	// Down for good: the body stays there, another crew member has taken over.
	const APawn* WorkerPawn = Cast<APawn>(Worker);
	const bool bLeftBehind = bWorkerWasControlled && WorkerPawn && !WorkerPawn->GetController();
	if (!Metro || !Worker || bLeftBehind || !Metro->IsTrainBrokenDown(Target)
		|| FVector::Dist(Worker->GetActorLocation(), GetComponentLocation()) > Settings->RepairReach)
	{
		// Walked away, or someone else (a Dispatch team) finished it.
		StopRepair();
		return;
	}

	// Banging metal in a tunnel: whatever lives there hears it.
	NoiseCountdown -= DeltaTime;
	if (NoiseCountdown <= 0.f && Settings->RepairNoiseLoudness > 0.f)
	{
		NoiseCountdown = Settings->RepairNoiseInterval;
		UAISense_Hearing::ReportNoiseEvent(this, GetComponentLocation(), Settings->RepairNoiseLoudness, Worker, 0.f, TEXT("MetroRepair"));
	}

	const float Progress = Metro->AddRepairProgress(Target, DeltaTime / FMath::Max(1.f, Settings->TrainRepairSeconds), Worker);
	if (Progress >= 1.f)
	{
		if (USoundBase* Done = Settings->RepairDoneSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Done, GetComponentLocation());
		}
		StopRepair();
	}
}

void UMetroServicePanelComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Repairer.Reset();
	if (LoopAudio)
	{
		LoopAudio->Stop();
		LoopAudio = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UMetroServicePanelComponent::SetMessage(const FText& Message, bool bSuccess)
{
	LastMessage = Message;
	OnPanelMessage(Message, bSuccess);
}

#undef LOCTEXT_NAMESPACE
