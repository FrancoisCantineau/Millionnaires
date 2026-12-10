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

	if (Offers.Remove(Mission) > 0)
	{
		OnOffersChanged.Broadcast();
	}

	ActiveMission = Mission;
	CompletedObjectives.Reset();
	FiredCues.Reset();
	EventObjectiveCounts.Reset();
	StartTime = Now();
	ClockOffset = 0.0;
	PressureLevel = 0;
	bLeftStartArea = false;

	World->GetTimerManager().SetTimer(TickHandle, this, &UMissionRunSubsystem::TickMission, ShipMission::TickInterval, true);
	SubscribeEventObjectives();

	UE_LOG(LogShipMission, Log, TEXT("Mission %s started: the ship clock runs."), *Mission->GetName());

	const bool bInStartArea = AreasInside.Contains(GetStartArea());
	SetState(bInStartArea ? EMissionRunState::Ready : EMissionRunState::Outbound);
	Publish(TAG_Event_Mission_Started);
	FireCues(EMissionCueTrigger::OnMissionStarted);

	if (IsMissionRunning() && !bInStartArea)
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

	// A cue listener may have ended the mission from Blueprint.
	if (!ActiveMission || !IsMissionRunning())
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
		&& !CompletedObjectives.HasTagExact(ObjectiveTag);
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
	if (State == EMissionRunState::Returning && AreasInside.Contains(GetReturnArea()))
	{
		UE_LOG(LogShipMission, Log, TEXT("Mission %s succeeded after %.0f s."),
			ActiveMission ? *ActiveMission->GetName() : TEXT("?"), GetElapsedTime());
		Publish(TAG_Event_Mission_Succeeded);
		GrantReward();
		FinishMission(EMissionRunState::Succeeded);
		FireCues(EMissionCueTrigger::OnSucceeded);
	}
}

void UMissionRunSubsystem::FinishMission(EMissionRunState FinalState)
{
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

void UMissionRunSubsystem::FireCue(int32 CueIndex)
{
	if (!ActiveMission || !ActiveMission->Cues.IsValidIndex(CueIndex))
	{
		return;
	}

	FiredCues.Add(CueIndex);

	// Copy: a listener could change the data asset's array while we broadcast.
	const FMissionCue Cue = ActiveMission->Cues[CueIndex];
	UE_LOG(LogShipMission, Verbose, TEXT("Cue %d fired (%s)."), CueIndex, *Cue.CueTag.ToString());

	if (Cue.bRaisesPressure)
	{
		++PressureLevel;
		OnPressureChanged.Broadcast(ActiveMission, PressureLevel);
		Publish(TAG_Event_Mission_PressureRaised);
	}

	OnMissionCue.Broadcast(ActiveMission, Cue);
	Publish(TAG_Event_Mission_Cue, Cue.CueTag);
}

void UMissionRunSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag) const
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
	if (ActiveMission && ActiveMission->MissionTag.IsValid())
	{
		Context.AdditionalTags.AddTag(ActiveMission->MissionTag);
	}
	if (ExtraTag.IsValid())
	{
		Context.AdditionalTags.AddTag(ExtraTag);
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
}

// ------------------------------------------------------------------
// Offers
// ------------------------------------------------------------------

bool UMissionRunSubsystem::OfferMission(UMissionDefinition* Mission)
{
	if (!Mission || Offers.Contains(Mission) || (IsMissionRunning() && ActiveMission == Mission))
	{
		return false;
	}
	Offers.Add(Mission);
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
	if (Offers.Remove(Mission) == 0)
	{
		return false;
	}
	OnOffersChanged.Broadcast();
	return true;
}

TArray<UMissionDefinition*> UMissionRunSubsystem::GetOfferedMissions() const
{
	TArray<UMissionDefinition*> Result;
	for (UMissionDefinition* Mission : Offers)
	{
		if (Mission)
		{
			Result.Add(Mission);
		}
	}
	return Result;
}

bool UMissionRunSubsystem::IsMissionOffered(const UMissionDefinition* Mission) const
{
	return Mission && Offers.Contains(Mission);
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
