#include "MissionRunSubsystem.h"

#include "ShipMissionTags.h"
#include "Event/GameplayEventBus.h"
#include "Core/GameplayEventContext.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogShipMission, Log, All);

namespace ShipMission
{
	/** The timer is checked 10 times per second: enough for cues and the HUD, cheap. */
	constexpr float TickInterval = 0.1f;
}

bool UMissionRunSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionRunSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	Super::Deinitialize();
}

// ------------------------------------------------------------------
// Public API
// ------------------------------------------------------------------

bool UMissionRunSubsystem::StartMission(UMissionDefinition* Mission)
{
	if (!Mission)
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

	ActiveMission = Mission;
	CompletedObjectives.Reset();
	FiredCues.Reset();
	bTimerRunning = false;
	bWarningSent = false;
	TimerEndTime = 0.0;

	UE_LOG(LogShipMission, Log, TEXT("Mission %s started (%.0f s)."), *Mission->GetName(), Mission->TimeLimitSeconds);

	SetState(EMissionRunState::Ready);
	Publish(TAG_Event_Mission_Started);

	// Start the timer now if asked, or if the player is not in the start area anyway.
	const bool bInStartArea = AreasInside.Contains(GetStartArea());
	if (Mission->bStartTimerImmediately || !bInStartArea)
	{
		StartTimer();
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

	// The cue above may have aborted the mission from Blueprint.
	if (!ActiveMission || !IsMissionRunning())
	{
		return;
	}

	if (CompletedObjectives.HasAllExact(ActiveMission->ObjectiveTags))
	{
		// Repairing before the timer started (objective inside the start area): start it now.
		if (!bTimerRunning)
		{
			StartTimer();
		}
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

	if (bTimerRunning)
	{
		FireCues(EMissionCueTrigger::OnEnterArea, AreaTag);
	}

	TrySucceed();
}

void UMissionRunSubsystem::TrySucceed()
{
	if (State == EMissionRunState::Returning && AreasInside.Contains(GetReturnArea()))
	{
		Publish(TAG_Event_Mission_Succeeded);
		FinishMission(EMissionRunState::Succeeded);
	}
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

	if (State == EMissionRunState::Ready && !bTimerRunning
		&& AreaTag == GetStartArea() && !AreasInside.Contains(AreaTag))
	{
		StartTimer();
	}
}

void UMissionRunSubsystem::AddTime(float Seconds)
{
	if (!IsMissionRunning() || !ActiveMission)
	{
		return;
	}
	if (bTimerRunning)
	{
		TimerEndTime += Seconds;
		if (GetTimeRemaining() > ActiveMission->WarningTimeRemaining)
		{
			bWarningSent = false;
		}
	}
}

bool UMissionRunSubsystem::IsMissionRunning() const
{
	return State == EMissionRunState::Ready
		|| State == EMissionRunState::Outbound
		|| State == EMissionRunState::Returning;
}

float UMissionRunSubsystem::GetTimeRemaining() const
{
	if (!ActiveMission)
	{
		return 0.f;
	}
	if (!bTimerRunning)
	{
		return IsMissionRunning() ? ActiveMission->TimeLimitSeconds : 0.f;
	}
	return FMath::Max(0.f, static_cast<float>(TimerEndTime - Now()));
}

bool UMissionRunSubsystem::IsObjectivePending(FGameplayTag ObjectiveTag) const
{
	return ActiveMission
		&& IsMissionRunning()
		&& ObjectiveTag.IsValid()
		&& ActiveMission->ObjectiveTags.HasTagExact(ObjectiveTag)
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

void UMissionRunSubsystem::StartTimer()
{
	UWorld* World = GetWorld();
	if (!World || !ActiveMission || bTimerRunning)
	{
		return;
	}

	bTimerRunning = true;
	TimerEndTime = Now() + ActiveMission->TimeLimitSeconds;
	World->GetTimerManager().SetTimer(TickHandle, this, &UMissionRunSubsystem::TickMission, ShipMission::TickInterval, true);

	if (State == EMissionRunState::Ready)
	{
		SetState(EMissionRunState::Outbound);
	}
	Publish(TAG_Event_Mission_TimerStarted);
	FireCues(EMissionCueTrigger::OnTimerStarted);

	// Cues for areas the player is already in (ex: timer started on mission start, outside the control room).
	TArray<FGameplayTag> Inside;
	AreasInside.GetKeys(Inside);
	for (const FGameplayTag& Area : Inside)
	{
		FireCues(EMissionCueTrigger::OnEnterArea, Area);
	}
}

void UMissionRunSubsystem::TickMission()
{
	if (!ActiveMission || !bTimerRunning || !IsMissionRunning())
	{
		return;
	}

	const float Remaining = GetTimeRemaining();

	FireCues(EMissionCueTrigger::AtTimeRemaining);
	if (!IsMissionRunning())
	{
		return;
	}

	if (!bWarningSent && ActiveMission->WarningTimeRemaining > 0.f && Remaining <= ActiveMission->WarningTimeRemaining)
	{
		bWarningSent = true;
		Publish(TAG_Event_Mission_TimeWarning);
	}

	if (Remaining <= 0.f)
	{
		UE_LOG(LogShipMission, Log, TEXT("Mission %s failed: time is up."), *ActiveMission->GetName());
		Publish(TAG_Event_Mission_Failed);
		FireCues(EMissionCueTrigger::OnFailed);
		FinishMission(EMissionRunState::Failed);
	}
}

void UMissionRunSubsystem::FinishMission(EMissionRunState FinalState)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	bTimerRunning = false;

	if (FinalState == EMissionRunState::Succeeded)
	{
		UE_LOG(LogShipMission, Log, TEXT("Mission %s succeeded."), ActiveMission ? *ActiveMission->GetName() : TEXT("?"));
		// Set the state before the cue so listeners of the cue see Succeeded.
		SetState(FinalState);
		FireCues(EMissionCueTrigger::OnSucceeded);
		return;
	}

	SetState(FinalState);
}

void UMissionRunSubsystem::FireCues(EMissionCueTrigger Trigger, FGameplayTag Filter)
{
	if (!ActiveMission)
	{
		return;
	}

	const float Remaining = GetTimeRemaining();

	// Iterate by index: a cue listener may abort the mission and clear ActiveMission.
	for (int32 Index = 0; ActiveMission && Index < ActiveMission->Cues.Num(); ++Index)
	{
		if (FiredCues.Contains(Index))
		{
			continue;
		}

		const FMissionCue& Cue = ActiveMission->Cues[Index];
		if (Cue.Trigger != Trigger)
		{
			continue;
		}

		bool bMatch = false;
		switch (Trigger)
		{
		case EMissionCueTrigger::AtTimeRemaining:
			bMatch = Remaining <= Cue.TimeRemaining;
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
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}
