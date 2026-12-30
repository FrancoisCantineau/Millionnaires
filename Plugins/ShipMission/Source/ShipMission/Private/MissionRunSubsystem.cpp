#include "MissionRunSubsystem.h"
#include "ShipMissionLog.h"

#include "ShipMissionTags.h"
#include "Event/GameplayEventBus.h"
#include "Core/GameplayEventContext.h"
#include "Time/GameClockSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"


namespace ShipMission
{
	/** The clock is checked 4 times per second: enough for escalation cues, cheap. */
	constexpr float TickInterval = 0.25f;
}

bool UMissionRunSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionRunSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameClockSubsystem* Clock = GetClock())
	{
		Clock->OnTimeRebased.AddUniqueDynamic(this, &UMissionRunSubsystem::HandleClockRebased);
	}
}

void UMissionRunSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	if (UGameClockSubsystem* Clock = GetClock())
	{
		Clock->OnTimeRebased.RemoveDynamic(this, &UMissionRunSubsystem::HandleClockRebased);
	}
	UnsubscribeEventObjectives();
	Super::Deinitialize();
}

// ------------------------------------------------------------------
// Public API
// ------------------------------------------------------------------

bool UMissionRunSubsystem::StartMission(UMissionDefinition* Mission)
{
	UWorld* World = GetWorld();
	if (!Mission || !World)
	{
		UE_LOG(LogShipMission, Warning, TEXT("StartMission: no mission given."));
		return false;
	}
	if (IsMissionRunning())
	{
		UE_LOG(LogShipMission, Warning, TEXT("StartMission(%s): a mission is already running (%s)."),
			*Mission->GetName(), ActiveMission ? *ActiveMission->GetName() : TEXT("?"));
		return false;
	}

	// A mission that waited on the dashboard keeps its clock and what already happened.
	FMissionProgress Progress;
	Progress.StartTime = Now();
	const int32 OfferIndex = FindOffer(Mission);
	const bool bWasOffered = OfferIndex != INDEX_NONE;
	if (bWasOffered)
	{
		Progress = Offers[OfferIndex];
		Offers.RemoveAt(OfferIndex);
	}

	ActiveMission = Mission;
	CompletedObjectives = Progress.CompletedObjectives;
	FiredCues = Progress.FiredCues;
	EventObjectiveCounts = Progress.EventCounts;
	StartTime = Progress.StartTime;
	ClockOffset = 0.0;
	PressureLevel = Progress.PressureLevel;
	bLeftStartArea = false;
	State = EMissionRunState::None; // the last mission's end: starting again must be announced

	World->GetTimerManager().SetTimer(TickHandle, this, &UMissionRunSubsystem::TickMission, ShipMission::TickInterval, true);
	SubscribeEventObjectives();

	UE_LOG(LogShipMission, Log, TEXT("Mission %s started, %.0f s after its problem appeared."), *Mission->GetName(), GetElapsedTime());

	const bool bInStartArea = AreasInside.Contains(GetStartArea());
	SetState(bInStartArea ? EMissionRunState::Ready : EMissionRunState::Outbound);
	if (bWasOffered)
	{
		OnOffersChanged.Broadcast();
	}
	Publish(TAG_Event_Mission_Started);
	FireCues(EMissionCueTrigger::OnMissionStarted);
	CatchUpEscalation();

	if (ActiveMission == Mission && IsMissionRunning() && !bInStartArea)
	{
		// The problem appeared while the player was already out.
		bLeftStartArea = true;
		Publish(TAG_Event_Mission_LeftStartArea);
		FireCues(EMissionCueTrigger::OnLeftStartArea);

		TArray<FGameplayTag> Inside;
		AreasInside.GetKeys(Inside);
		for (const FGameplayTag& Area : Inside)
		{
			FireCues(EMissionCueTrigger::OnEnterArea, Area);
		}
	}
	return true;
}

bool UMissionRunSubsystem::CanTakeMission(const UMissionDefinition* Mission) const
{
	if (!Mission)
	{
		return false;
	}
	return !IsMissionRunning() || (State == EMissionRunState::Ready && ActiveMission != Mission);
}

bool UMissionRunSubsystem::TakeMission(UMissionDefinition* Mission)
{
	if (!CanTakeMission(Mission))
	{
		return false;
	}
	if (IsMissionRunning())
	{
		// Not gone yet: the other problem waits on the dashboard, with the time already lost.
		MoveRunningToOffers();
	}
	return StartMission(Mission);
}

void UMissionRunSubsystem::MoveRunningToOffers()
{
	const FMissionProgress Previous = MakeProgress();
	Publish(TAG_Event_Mission_Aborted);
	FinishMission(EMissionRunState::Aborted);
	const int32 Known = FindOffer(Previous.Mission);
	if (Known == INDEX_NONE)
	{
		Offers.Add(Previous);
	}
	else
	{
		Offers[Known] = Previous; // a listener offered it again: keep its clock
	}
	OnOffersChanged.Broadcast();
}

bool UMissionRunSubsystem::PostponeMission()
{
	if (!ActiveMission || (State != EMissionRunState::Ready && State != EMissionRunState::Outbound))
	{
		return false;
	}
	MoveRunningToOffers();
	return true;
}

void UMissionRunSubsystem::ResolveMissionExternally()
{
	if (!IsMissionRunning() || State == EMissionRunState::Returning)
	{
		return;
	}
	if (State == EMissionRunState::Ready)
	{
		AbortMission();
		return;
	}
	// Several passes: an objective of a later step only opens once the ones before are done.
	const UMissionDefinition* Mission = ActiveMission;
	const FGameplayTagContainer Required = Mission->GetRequiredObjectives();
	for (int32 Pass = 0; Pass < Required.Num(); ++Pass)
	{
		for (const FGameplayTag& Objective : Required)
		{
			if (ActiveMission != Mission || !IsMissionRunning() || State == EMissionRunState::Returning)
			{
				return; // done, or a listener ended the mission or started another
			}
			CompleteObjective(Objective); // ignored when already done
		}
	}
}

void UMissionRunSubsystem::AbortMission()
{
	if (!IsMissionRunning())
	{
		return;
	}
	Publish(TAG_Event_Mission_Aborted);
	FinishMission(EMissionRunState::Aborted);
}

void UMissionRunSubsystem::FailMission()
{
	if (!IsMissionRunning())
	{
		return;
	}
	UE_LOG(LogShipMission, Log, TEXT("Mission %s failed."), ActiveMission ? *ActiveMission->GetName() : TEXT("?"));
	Publish(TAG_Event_Mission_Failed);
	FireCues(EMissionCueTrigger::OnFailed);
	FinishMission(EMissionRunState::Failed);
}

bool UMissionRunSubsystem::LoseMission(UMissionDefinition* Mission)
{
	if (!Mission)
	{
		return false;
	}
	if (IsMissionRunning() && ActiveMission == Mission)
	{
		FailMission();
		return true;
	}
	if (!WithdrawOffer(Mission))
	{
		return false;
	}
	UE_LOG(LogShipMission, Log, TEXT("Mission %s lost: nobody went in time."), *Mission->GetName());
	// Not Event.Mission.Failed: that one ends the running mission for those who listen (crew relay).
	PublishFor(Mission, TAG_Event_Mission_Lost, FGameplayTag(), /*bWithPayload*/ true);
	const TArray<FMissionCue> Cues = Mission->Cues; // copy: a listener could change the data asset
	for (const FMissionCue& Cue : Cues)
	{
		if (Cue.Trigger == EMissionCueTrigger::OnFailed)
		{
			PlayCue(Mission, Cue);
		}
	}
	return true;
}

void UMissionRunSubsystem::PlayCue(UMissionDefinition* Mission, const FMissionCue& InCue)
{
	FMissionCue Cue = InCue;
	OnEditCue.Broadcast(Mission, Cue);
	OnMissionCue.Broadcast(Mission, Cue);
	PublishFor(Mission, TAG_Event_Mission_Cue, Cue.CueTag, /*bWithPayload*/ false);
}

void UMissionRunSubsystem::CompleteObjective(FGameplayTag ObjectiveTag)
{
	if (!IsObjectivePending(ObjectiveTag))
	{
		return;
	}

	CompletedObjectives.AddTag(ObjectiveTag);
	UE_LOG(LogShipMission, Log, TEXT("Objective %s completed."), *ObjectiveTag.ToString());

	OnObjectiveCompleted.Broadcast(ActiveMission, ObjectiveTag);
	Publish(TAG_Event_Mission_ObjectiveCompleted, ObjectiveTag);
	FireCues(EMissionCueTrigger::OnObjectiveCompleted, ObjectiveTag);

	// A listener may have ended the mission, or completed the last objective (already returning).
	if (!ActiveMission || !IsMissionRunning() || State == EMissionRunState::Returning)
	{
		return;
	}

	if (CompletedObjectives.HasAllExact(ActiveMission->GetRequiredObjectives()))
	{
		SetState(EMissionRunState::Returning);
		Publish(TAG_Event_Mission_Returning);
		FireCues(EMissionCueTrigger::OnReturning);

		// Already standing in the return area: done.
		TrySucceed();
	}
}

void UMissionRunSubsystem::NotifyPlayerEnteredArea(FGameplayTag AreaTag)
{
	if (!AreaTag.IsValid())
	{
		return;
	}

	// Counted per volume so two overlapping volumes of one area don't break "inside".
	AreasInside.FindOrAdd(AreaTag)++;

	if (!IsMissionRunning())
	{
		return;
	}

	if (bLeftStartArea)
	{
		FireCues(EMissionCueTrigger::OnEnterArea, AreaTag);
	}

	TrySucceed();
}

void UMissionRunSubsystem::NotifyPlayerLeftArea(FGameplayTag AreaTag)
{
	if (!AreaTag.IsValid())
	{
		return;
	}

	if (int32* Count = AreasInside.Find(AreaTag))
	{
		if (--(*Count) <= 0)
		{
			AreasInside.Remove(AreaTag);
		}
	}

	if (IsMissionRunning() && !bLeftStartArea && AreaTag == GetStartArea() && !AreasInside.Contains(AreaTag))
	{
		bLeftStartArea = true;
		if (State == EMissionRunState::Ready)
		{
			SetState(EMissionRunState::Outbound);
		}
		Publish(TAG_Event_Mission_LeftStartArea);
		FireCues(EMissionCueTrigger::OnLeftStartArea);
	}
}

void UMissionRunSubsystem::AdvanceClock(float Seconds)
{
	if (Seconds <= 0.f)
	{
		return;
	}
	if (UGameClockSubsystem* Clock = GetClock())
	{
		Clock->AdvanceTime(Seconds); // the whole ship moves forward: incidents escalate too
	}
	else if (IsMissionRunning())
	{
		ClockOffset += Seconds;
	}
	TickMission();
}

bool UMissionRunSubsystem::IsMissionRunning() const
{
	return State == EMissionRunState::Ready
		|| State == EMissionRunState::Outbound
		|| State == EMissionRunState::Returning;
}

float UMissionRunSubsystem::GetElapsedTime() const
{
	if (!ActiveMission || State == EMissionRunState::None)
	{
		return 0.f;
	}
	return static_cast<float>(Now() - StartTime + ClockOffset);
}

bool UMissionRunSubsystem::IsObjectivePending(FGameplayTag ObjectiveTag) const
{
	return ActiveMission
		&& IsMissionRunning()
		&& ObjectiveTag.IsValid()
		&& ActiveMission->GetRequiredObjectives().HasTagExact(ObjectiveTag)
		&& !CompletedObjectives.HasTagExact(ObjectiveTag)
		&& ActiveMission->IsObjectiveOpen(ObjectiveTag, CompletedObjectives);
}

// ------------------------------------------------------------------
// Internals
// ------------------------------------------------------------------

void UMissionRunSubsystem::SetState(EMissionRunState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;
	OnMissionStateChanged.Broadcast(ActiveMission, NewState);
}

void UMissionRunSubsystem::TickMission()
{
	if (!ActiveMission || !IsMissionRunning())
	{
		return;
	}
	FireCues(EMissionCueTrigger::AtElapsed);
}

void UMissionRunSubsystem::TrySucceed()
{
	FMissionReturnHold Hold;
	if (State == EMissionRunState::Returning && AreasInside.Contains(GetReturnArea()) && !GetReturnHold(Hold))
	{
		UE_LOG(LogShipMission, Log, TEXT("Mission %s succeeded after %.0f s."),
			ActiveMission ? *ActiveMission->GetName() : TEXT("?"), GetElapsedTime());
		Publish(TAG_Event_Mission_Succeeded);
		GrantReward();
		FinishMission(EMissionRunState::Succeeded);
		FireCues(EMissionCueTrigger::OnSucceeded);
	}
}

void UMissionRunSubsystem::SetReturnHolder(FName Holder)
{
	if (State == EMissionRunState::Returning)
	{
		ReturnHolder = Holder;
		TrySucceed();
	}
}

bool UMissionRunSubsystem::GetReturnHold(FMissionReturnHold& OutHold) const
{
	return State == EMissionRunState::Returning && !ReturnHolder.IsNone()
		&& DescribeReturnHold.IsBound() && DescribeReturnHold.Execute(ReturnHolder, OutHold);
}

void UMissionRunSubsystem::FinishMission(EMissionRunState FinalState)
{
	ReturnHolder = NAME_None;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	UnsubscribeEventObjectives();
	SetState(FinalState);
}

void UMissionRunSubsystem::FireCues(EMissionCueTrigger Trigger, FGameplayTag Filter)
{
	if (!ActiveMission)
	{
		return;
	}

	const float Elapsed = GetElapsedTime();

	// Iterate by index: a cue listener may start another mission and change ActiveMission.
	UMissionDefinition* Mission = ActiveMission;
	for (int32 Index = 0; ActiveMission == Mission && Index < Mission->Cues.Num(); ++Index)
	{
		if (FiredCues.Contains(Index))
		{
			continue;
		}

		const FMissionCue& Cue = Mission->Cues[Index];
		if (Cue.Trigger != Trigger)
		{
			continue;
		}

		bool bMatch = false;
		switch (Trigger)
		{
		case EMissionCueTrigger::AtElapsed:
			bMatch = Elapsed >= Cue.ElapsedSeconds;
			break;
		case EMissionCueTrigger::OnEnterArea:
			bMatch = Cue.AreaTag.IsValid() && Filter.MatchesTag(Cue.AreaTag);
			break;
		case EMissionCueTrigger::OnObjectiveCompleted:
			bMatch = !Cue.ObjectiveTag.IsValid() || Cue.ObjectiveTag == Filter;
			break;
		default:
			bMatch = true;
			break;
		}

		if (bMatch)
		{
			FireCue(Index);
		}
	}
}

void UMissionRunSubsystem::CatchUpEscalation()
{
	const UMissionDefinition* Mission = ActiveMission;
	const float Elapsed = GetElapsedTime();
	for (int32 Index = 0; Mission && ActiveMission == Mission && IsMissionRunning() && Index < Mission->Cues.Num(); ++Index)
	{
		const FMissionCue& Cue = Mission->Cues[Index];
		// Steps due right now (0 s) are not late: the tick says them normally.
		if (Cue.Trigger == EMissionCueTrigger::AtElapsed && Cue.ElapsedSeconds + 1.f < Elapsed && !FiredCues.Contains(Index))
		{
			FireCue(Index, /*bSilent*/ true);
		}
	}
}

void UMissionRunSubsystem::FireCue(int32 CueIndex, bool bSilent)
{
	if (!ActiveMission || !ActiveMission->Cues.IsValidIndex(CueIndex))
	{
		return;
	}

	FiredCues.Add(CueIndex);

	// Copy: a listener could change the data asset's array while we broadcast.
	FMissionCue Cue = ActiveMission->Cues[CueIndex];
	if (bSilent)
	{
		Cue.Voice = nullptr;
		Cue.Subtitle = FText::GetEmpty();
	}
	UE_LOG(LogShipMission, Verbose, TEXT("Cue %d fired (%s)."), CueIndex, *Cue.CueTag.ToString());

	if (Cue.bRaisesPressure)
	{
		++PressureLevel;
		OnPressureChanged.Broadcast(ActiveMission, PressureLevel);
		Publish(TAG_Event_Mission_PressureRaised);
	}

	OnEditCue.Broadcast(ActiveMission, Cue);
	OnMissionCue.Broadcast(ActiveMission, Cue);
	Publish(TAG_Event_Mission_Cue, Cue.CueTag);
}

void UMissionRunSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag) const
{
	PublishFor(ActiveMission, EventTag, ExtraTag, /*bWithPayload*/ false);
}

void UMissionRunSubsystem::PublishFor(UMissionDefinition* Mission, const FGameplayTag& EventTag, const FGameplayTag& ExtraTag, bool bWithPayload) const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	FEventContext Context;
	Context.EventTag = EventTag;
	Context.WorldTimeSeconds = World->GetTimeSeconds();
	if (Mission && Mission->MissionTag.IsValid())
	{
		Context.AdditionalTags.AddTag(Mission->MissionTag);
	}
	if (ExtraTag.IsValid())
	{
		Context.AdditionalTags.AddTag(ExtraTag);
	}
	if (bWithPayload)
	{
		Context.Payload = Mission;
	}
	Bus->Broadcast(EventTag, Context);
}

FGameplayTag UMissionRunSubsystem::GetStartArea() const
{
	return (ActiveMission && ActiveMission->StartAreaTag.IsValid()) ? ActiveMission->StartAreaTag : FGameplayTag(TAG_Area_ControlRoom);
}

FGameplayTag UMissionRunSubsystem::GetReturnArea() const
{
	return (ActiveMission && ActiveMission->ReturnAreaTag.IsValid()) ? ActiveMission->ReturnAreaTag : FGameplayTag(TAG_Area_ControlRoom);
}

double UMissionRunSubsystem::Now() const
{
	if (const UGameClockSubsystem* Clock = GetClock())
	{
		return Clock->GetGameTimeSeconds();
	}
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

UGameClockSubsystem* UMissionRunSubsystem::GetClock() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr;
}

void UMissionRunSubsystem::HandleClockRebased(double Delta)
{
	// The elapsed time of the run stays the same when a save moves the clock.
	StartTime += Delta;
	for (FMissionProgress& Offer : Offers)
	{
		Offer.StartTime += Delta;
	}
}

// ------------------------------------------------------------------
// Offers
// ------------------------------------------------------------------

bool UMissionRunSubsystem::OfferMission(UMissionDefinition* Mission)
{
	if (!Mission || IsMissionOffered(Mission) || (IsMissionRunning() && ActiveMission == Mission))
	{
		return false;
	}
	FMissionProgress& Offer = Offers.AddDefaulted_GetRef();
	Offer.Mission = Mission;
	Offer.StartTime = Now();
	UE_LOG(LogShipMission, Log, TEXT("Mission %s offered on the dashboard."), *Mission->GetName());

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		FEventContext Context;
		Context.EventTag = TAG_Event_Mission_Offered;
		if (Mission->MissionTag.IsValid())
		{
			Context.AdditionalTags.AddTag(Mission->MissionTag);
		}
		Context.Payload = Mission;
		Bus->Broadcast(TAG_Event_Mission_Offered, Context);
	}
	OnOffersChanged.Broadcast();
	return true;
}

bool UMissionRunSubsystem::WithdrawOffer(UMissionDefinition* Mission)
{
	const int32 Index = FindOffer(Mission);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Offers.RemoveAt(Index);
	OnOffersChanged.Broadcast();
	return true;
}

TArray<UMissionDefinition*> UMissionRunSubsystem::GetOfferedMissions() const
{
	TArray<UMissionDefinition*> Result;
	for (const FMissionProgress& Offer : Offers)
	{
		if (Offer.Mission)
		{
			Result.Add(Offer.Mission);
		}
	}
	return Result;
}

int32 UMissionRunSubsystem::FindOffer(const UMissionDefinition* Mission) const
{
	return Offers.IndexOfByPredicate([Mission](const FMissionProgress& Offer) { return Mission && Offer.Mission == Mission; });
}

float UMissionRunSubsystem::GetTimeSinceProblem(const UMissionDefinition* Mission) const
{
	if (Mission && Mission == ActiveMission && IsMissionRunning())
	{
		return GetElapsedTime();
	}
	const int32 Index = FindOffer(Mission);
	return Index != INDEX_NONE ? static_cast<float>(Now() - Offers[Index].StartTime) : 0.f;
}

bool UMissionRunSubsystem::IsMissionOffered(const UMissionDefinition* Mission) const
{
	return FindOffer(Mission) != INDEX_NONE;
}

void UMissionRunSubsystem::SetMissionNote(const UMissionDefinition* Mission, FName Source, const FText& Status, const TArray<FText>& Lines, bool bHelpOnTheWay)
{
	if (!Mission)
	{
		return;
	}
	const bool bEmpty = Status.IsEmpty() && Lines.IsEmpty();
	TArray<FMissionNote>* Existing = Notes.Find(Mission);
	if (bEmpty)
	{
		if (Existing)
		{
			Existing->RemoveAll([Source](const FMissionNote& Note) { return Note.Source == Source; });
			if (Existing->IsEmpty())
			{
				Notes.Remove(Mission);
			}
		}
		return;
	}
	TArray<FMissionNote>& List = Existing ? *Existing : Notes.Add(Mission);
	FMissionNote* Note = List.FindByPredicate([Source](const FMissionNote& Other) { return Other.Source == Source; });
	if (!Note)
	{
		Note = &List.AddDefaulted_GetRef();
		Note->Source = Source;
	}
	Note->Status = Status;
	Note->Lines = Lines;
	Note->bHelpOnTheWay = bHelpOnTheWay;
}

bool UMissionRunSubsystem::IsHelpOnTheWay(const UMissionDefinition* Mission) const
{
	const TArray<FMissionNote>* Found = Mission ? Notes.Find(Mission) : nullptr;
	return Found && Found->ContainsByPredicate([](const FMissionNote& Note) { return Note.bHelpOnTheWay; });
}

TArray<FMissionNote> UMissionRunSubsystem::GetMissionNotes(const UMissionDefinition* Mission) const
{
	const TArray<FMissionNote>* Found = Mission ? Notes.Find(Mission) : nullptr;
	return Found ? *Found : TArray<FMissionNote>();
}

// ------------------------------------------------------------------
// What the level holds
// ------------------------------------------------------------------

bool UMissionRunSubsystem::AreObjectivesPlaced(const UMissionDefinition* Mission) const
{
	if (!Mission)
	{
		return false;
	}
	for (const FGameplayTag& Objective : Mission->ObjectiveTags)
	{
		if (!PlacedObjectives.Contains(Objective))
		{
			return false;
		}
	}
	return true;
}

void UMissionRunSubsystem::AddPlacedObjective(const FGameplayTag& ObjectiveTag)
{
	if (ObjectiveTag.IsValid())
	{
		PlacedObjectives.FindOrAdd(ObjectiveTag)++;
		OnObjectivesPlaced.Broadcast();
	}
}

void UMissionRunSubsystem::RemovePlacedObjective(const FGameplayTag& ObjectiveTag)
{
	int32* Count = PlacedObjectives.Find(ObjectiveTag);
	if (Count && --(*Count) <= 0)
	{
		PlacedObjectives.Remove(ObjectiveTag);
	}
}

// ------------------------------------------------------------------
// Save
// ------------------------------------------------------------------

FMissionProgress UMissionRunSubsystem::MakeProgress() const
{
	FMissionProgress Progress;
	Progress.Mission = ActiveMission;
	Progress.StartTime = StartTime - ClockOffset;
	Progress.FiredCues = FiredCues;
	Progress.PressureLevel = PressureLevel;
	Progress.CompletedObjectives = CompletedObjectives;
	Progress.EventCounts = EventObjectiveCounts;
	return Progress;
}

FMissionProgressSaveData UMissionRunSubsystem::ToSaveData(const FMissionProgress& Progress, double Now)
{
	FMissionProgressSaveData Data;
	Data.Mission = Progress.Mission.Get();
	Data.ElapsedSeconds = Now - Progress.StartTime;
	Data.FiredCues = Progress.FiredCues.Array();
	Data.PressureLevel = Progress.PressureLevel;
	Data.CompletedObjectives = Progress.CompletedObjectives;
	Data.EventCounts = Progress.EventCounts;
	return Data;
}

bool UMissionRunSubsystem::FromSaveData(const FMissionProgressSaveData& Data, double Now, FMissionProgress& OutProgress)
{
	OutProgress = FMissionProgress();
	OutProgress.Mission = Data.Mission.LoadSynchronous();
	if (!OutProgress.Mission)
	{
		return false;
	}
	OutProgress.StartTime = Now - Data.ElapsedSeconds;
	for (const int32 Index : Data.FiredCues)
	{
		OutProgress.FiredCues.Add(Index);
	}
	OutProgress.PressureLevel = Data.PressureLevel;
	OutProgress.CompletedObjectives = Data.CompletedObjectives;
	OutProgress.EventCounts = Data.EventCounts;
	return true;
}

FMissionRunSaveData UMissionRunSubsystem::GetSaveData() const
{
	FMissionRunSaveData Data;
	const double Time = Now();
	for (const FMissionProgress& Offer : Offers)
	{
		Data.Offers.Add(ToSaveData(Offer, Time));
	}
	if (ActiveMission && IsMissionRunning())
	{
		Data.State = State;
		Data.Running = ToSaveData(MakeProgress(), Time);
		Data.bLeftStartArea = bLeftStartArea;
		Data.ReturnHolder = ReturnHolder;
	}
	return Data;
}

void UMissionRunSubsystem::RestoreSaveData(const FMissionRunSaveData& Data)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Time = Now();

	// What ran here belongs to the time line we leave: gone, without the cost of a failure.
	if (IsMissionRunning())
	{
		Publish(TAG_Event_Mission_Aborted);
	}
	World->GetTimerManager().ClearTimer(TickHandle);
	UnsubscribeEventObjectives();
	ActiveMission = nullptr;
	ReturnHolder = NAME_None;
	SetState(EMissionRunState::None);

	Offers.Reset();
	for (const FMissionProgressSaveData& Saved : Data.Offers)
	{
		FMissionProgress Offer;
		if (FromSaveData(Saved, Time, Offer))
		{
			Offers.Add(Offer);
		}
	}

	FMissionProgress Running;
	if (Data.State != EMissionRunState::None && FromSaveData(Data.Running, Time, Running))
	{
		ActiveMission = Running.Mission;
		StartTime = Running.StartTime;
		ClockOffset = 0.0;
		FiredCues = Running.FiredCues;
		PressureLevel = Running.PressureLevel;
		CompletedObjectives = Running.CompletedObjectives;
		EventObjectiveCounts = Running.EventCounts;
		bLeftStartArea = Data.bLeftStartArea;
		ReturnHolder = Data.ReturnHolder;

		World->GetTimerManager().SetTimer(TickHandle, this, &UMissionRunSubsystem::TickMission, ShipMission::TickInterval, true);
		SubscribeEventObjectives();
		SetState(Data.State);
		// The systems that only know a mission runs by this event (crew relay) need it again.
		Publish(TAG_Event_Mission_Started);
	}
	OnOffersChanged.Broadcast();
}

// ------------------------------------------------------------------
// Event objectives
// ------------------------------------------------------------------

void UMissionRunSubsystem::SubscribeEventObjectives()
{
	UnsubscribeEventObjectives();

	UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld());
	if (!Bus || !ActiveMission)
	{
		return;
	}

	for (int32 Index = 0; Index < ActiveMission->EventObjectives.Num(); ++Index)
	{
		const FMissionEventObjective& Objective = ActiveMission->EventObjectives[Index];
		if (!Objective.ObjectiveTag.IsValid() || !Objective.EventTag.IsValid())
		{
			UE_LOG(LogShipMission, Warning, TEXT("Mission %s: event objective %d needs an ObjectiveTag and an EventTag."), *ActiveMission->GetName(), Index);
			continue;
		}

		TWeakObjectPtr<UMissionRunSubsystem> WeakThis(this);
		const FDelegateHandle Handle = Bus->SubscribeNative(Objective.EventTag, this, [WeakThis, Index](const FEventContext& Context)
		{
			if (UMissionRunSubsystem* Self = WeakThis.Get())
			{
				Self->HandleObjectiveEvent(Index, Context);
			}
		}, true);
		EventObjectiveHandles.Emplace(Objective.EventTag, Handle);
	}
}

void UMissionRunSubsystem::UnsubscribeEventObjectives()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : EventObjectiveHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	EventObjectiveHandles.Reset();
}

void UMissionRunSubsystem::HandleObjectiveEvent(int32 ObjectiveIndex, const FEventContext& Context)
{
	if (!ActiveMission || !IsMissionRunning() || !ActiveMission->EventObjectives.IsValidIndex(ObjectiveIndex))
	{
		return;
	}

	const FMissionEventObjective& Objective = ActiveMission->EventObjectives[ObjectiveIndex];
	if (!IsObjectivePending(Objective.ObjectiveTag))
	{
		return;
	}
	if (!Objective.RequiredEventTags.IsEmpty() && !Context.AdditionalTags.HasAll(Objective.RequiredEventTags))
	{
		return;
	}

	const int32 Target = FMath::Max(Objective.Count, 1);
	int32& Current = EventObjectiveCounts.FindOrAdd(ObjectiveIndex);
	Current = FMath::Min(Current + 1, Target);
	const int32 Reached = Current; // CompleteObjective may reset the map through a listener
	OnObjectiveProgress.Broadcast(ActiveMission, Objective.ObjectiveTag, Reached, Target);

	if (Reached >= Target)
	{
		CompleteObjective(Objective.ObjectiveTag);
	}
}

bool UMissionRunSubsystem::GetObjectiveProgress(FGameplayTag ObjectiveTag, int32& Current, int32& Target) const
{
	Current = 0;
	Target = 0;
	if (!ActiveMission || !ActiveMission->GetRequiredObjectives().HasTagExact(ObjectiveTag))
	{
		return false;
	}

	Target = 1;
	for (int32 Index = 0; Index < ActiveMission->EventObjectives.Num(); ++Index)
	{
		const FMissionEventObjective& Objective = ActiveMission->EventObjectives[Index];
		if (Objective.ObjectiveTag == ObjectiveTag)
		{
			Target = FMath::Max(Objective.Count, 1);
			const int32* Count = EventObjectiveCounts.Find(Index);
			Current = Count ? *Count : 0;
			break;
		}
	}
	if (CompletedObjectives.HasTagExact(ObjectiveTag))
	{
		Current = Target;
	}
	return true;
}

// ------------------------------------------------------------------
// Reward
// ------------------------------------------------------------------

void UMissionRunSubsystem::GrantReward()
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld());
	if (!Bus || !ActiveMission)
	{
		return;
	}

	const FMissionReward& Reward = ActiveMission->Reward;

	FEventContext Context;
	Context.EventTag = TAG_Event_Mission_Reward;
	Context.AdditionalTags = Reward.RewardTags;
	if (ActiveMission->MissionTag.IsValid())
	{
		Context.AdditionalTags.AddTag(ActiveMission->MissionTag);
	}
	Context.Magnitude = static_cast<float>(Reward.Money);
	Context.Payload = ActiveMission;
	Bus->Broadcast(TAG_Event_Mission_Reward, Context);

	// Owned by the ShipShortcuts plugin: invalid (and skipped) when it is disabled.
	const FGameplayTag UnlockRequest = FGameplayTag::RequestGameplayTag(TEXT("Event.Shortcut.UnlockRequested"), false);
	if (UnlockRequest.IsValid())
	{
		for (const FGameplayTag& Shortcut : Reward.UnlockShortcuts)
		{
			FEventContext Unlock;
			Unlock.EventTag = UnlockRequest;
			Unlock.AdditionalTags.AddTag(Shortcut);
			Bus->Broadcast(UnlockRequest, Unlock);
		}
	}
}
