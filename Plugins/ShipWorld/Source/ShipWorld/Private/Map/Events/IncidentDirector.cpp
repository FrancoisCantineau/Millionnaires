#include "Map/Events/IncidentDirector.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Engine/World.h"
#include "Map/Events/IncidentDefinition.h"
#include "Map/Events/IncidentManager.h"
#include "ShipWorldModule.h"
#include "ShipWorldSettings.h"
#include "Time/GameClockSubsystem.h"

bool UIncidentDirector::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UIncidentDirector::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (GetDefault<UShipWorldSettings>()->RandomIncidents.Num() > 0)
	{
		ScheduleNext();
		SaveEntry.Start(*this, TEXT("IncidentDirector"));
	}
}

void UIncidentDirector::Deinitialize()
{
	SaveEntry.Stop();
	CancelNext();
	Super::Deinitialize();
}

void UIncidentDirector::CancelNext()
{
	if (ScheduledHandle > 0)
	{
		if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld()))
		{
			Clock->CancelScheduled(ScheduledHandle);
		}
		ScheduledHandle = 0;
	}
}

double UIncidentDirector::GetNextAttemptTime() const
{
	const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld());
	return Clock && ScheduledHandle > 0 ? Clock->GetScheduledTime(ScheduledHandle) : -1.0;
}

FInstancedStruct UIncidentDirector::CaptureState_Implementation() const
{
	FIncidentDirectorSaveData Data;
	const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld());
	const double Next = GetNextAttemptTime();
	if (Clock && Next >= 0.0)
	{
		Data.SecondsLeft = FMath::Max(0.0, Next - Clock->GetGameTimeSeconds());
	}
	return FInstancedStruct::Make(Data);
}

void UIncidentDirector::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FIncidentDirectorSaveData* Data = InState.GetPtr<FIncidentDirectorSaveData>();
	if (Data && Data->SecondsLeft >= 0.0)
	{
		CancelNext();
		ScheduleIn(Data->SecondsLeft);
	}
}

void UIncidentDirector::SetPaused(FName Reason, bool bPaused)
{
	if (bPaused)
	{
		PauseReasons.Add(Reason);
	}
	else
	{
		PauseReasons.Remove(Reason);
	}
}

void UIncidentDirector::ScheduleNext()
{
	UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld());
	if (!Clock)
	{
		return;
	}
	const UShipWorldSettings* Settings = GetDefault<UShipWorldSettings>();
	// Exponential waiting time: problems arrive irregularly, like real failures.
	const double Mean = FMath::Max(0.1, static_cast<double>(Settings->MeanGameHoursBetweenRandomIncidents));
	const double Hours = -Mean * FMath::Loge(FMath::Max(KINDA_SMALL_NUMBER, 1.0 - FMath::FRand()));
	// The time the last one was held back is taken off: as many problems over a game, better placed.
	const double Shortest = Clock->HoursToGameSeconds(Settings->MinGameHoursBetweenRandomIncidents);
	const double Drawn = FMath::Max(Shortest, Clock->HoursToGameSeconds(static_cast<float>(Hours)));
	const double Caught = FMath::Min(HeldSeconds, Drawn - Shortest);
	HeldSeconds -= Caught;
	ScheduleIn(Drawn - Caught);
}

void UIncidentDirector::ScheduleIn(double GameSeconds)
{
	UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld());
	if (!Clock)
	{
		return;
	}
	TWeakObjectPtr<UIncidentDirector> WeakThis(this);
	ScheduledHandle = Clock->ScheduleNativeIn(GameSeconds, this, [WeakThis]()
	{
		if (UIncidentDirector* Self = WeakThis.Get())
		{
			Self->HandleAttempt();
		}
	});
}

void UIncidentDirector::HandleAttempt()
{
	ScheduledHandle = 0;
	if (!IsPaused())
	{
		// Not on top of something else: a little later then.
		const float Wait = UGameplayBeatSubsystem::GetWait(this, TEXT("Problem"), TEXT("RandomIncident"));
		const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld());
		if (Wait > 0.f && Clock)
		{
			const double Seconds = Wait * FMath::Max(0.1f, Clock->GetTimeScale());
			HeldSeconds += Seconds;
			ScheduleIn(Seconds);
			return;
		}
		if (TriggerRandomIncident())
		{
			UGameplayBeatSubsystem::Report(this, TEXT("Problem"), TEXT("RandomIncident"));
		}
	}
	ScheduleNext();
}

bool UIncidentDirector::TriggerRandomIncident()
{
	UIncidentManager* Manager = UIncidentManager::Get(GetWorld());
	const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld());
	const UShipWorldSettings* Settings = GetDefault<UShipWorldSettings>();
	if (!Manager || Manager->GetActiveIncidents().Num() >= Settings->MaxActiveIncidentsForRandom)
	{
		return false;
	}
	const int32 Day = Clock ? Clock->GetDay() : 1;

	// Weighted pick among entries allowed today whose problem is not already running.
	TArray<const FRandomIncidentEntry*> Candidates;
	float TotalWeight = 0.f;
	for (const FRandomIncidentEntry& Entry : Settings->RandomIncidents)
	{
		if (Entry.Weight <= 0.f || Entry.FromDay > Day || Entry.Zones.IsEmpty() || Entry.Definition.IsNull())
		{
			continue;
		}
		Candidates.Add(&Entry);
		TotalWeight += Entry.Weight;
	}
	if (Candidates.IsEmpty() || TotalWeight <= 0.f)
	{
		return false;
	}
	float Roll = FMath::FRand() * TotalWeight;
	const FRandomIncidentEntry* Picked = Candidates.Last();
	for (const FRandomIncidentEntry* Entry : Candidates)
	{
		Roll -= Entry->Weight;
		if (Roll <= 0.f)
		{
			Picked = Entry;
			break;
		}
	}

	UIncidentDefinition* Definition = Picked->Definition.LoadSynchronous();
	if (!Definition)
	{
		return false;
	}
	TArray<FGameplayTag> Zones;
	Picked->Zones.GetGameplayTagArray(Zones);
	// Prefer a zone where this problem is not already happening.
	Zones.RemoveAll([Manager, Definition](const FGameplayTag& Zone) { return Manager->HasActiveIncident(Definition->IncidentTag, Zone); });
	if (Zones.IsEmpty())
	{
		return false;
	}
	const FGameplayTag Zone = Zones[FMath::RandRange(0, Zones.Num() - 1)];
	UE_LOG(LogShipWorld, Log, TEXT("Incident director: %s in %s (day %d)."), *Definition->GetName(), *Zone.ToString(), Day);
	return Manager->TriggerIncidentFromDefinition(Definition, Zone).IsValid();
}
