#include "MissionCampaignSubsystem.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "MissionCampaignLog.h"
#include "MissionCampaignSettings.h"
#include "MissionCampaignTags.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "MissionCampaign"

DEFINE_LOG_CATEGORY(LogMissionCampaign);

namespace MissionCampaignPrivate
{
	constexpr float TickSeconds = 1.f;
	/** A mission dropped may come back on the dashboard in the next frames (its incident still lasts). */
	constexpr float MissingGrace = 3.f;
	static const FName NoteSource(TEXT("Campaign"));

	static double RandomIn(const FVector2D& Range)
	{
		return FMath::FRandRange(FMath::Min(Range.X, Range.Y), FMath::Max(Range.X, Range.Y));
	}

	/** Published by the RepairPoints plugin: invalid, and never heard, without it. */
	static FGameplayTag MakeshiftTag()
	{
		return FGameplayTag::RequestGameplayTag(TEXT("Event.Repair.Makeshift"), /*ErrorIfNotFound*/ false);
	}
}

using namespace MissionCampaignPrivate;

UMissionCampaignSubsystem* UMissionCampaignSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UMissionCampaignSubsystem>() : nullptr;
}

bool UMissionCampaignSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionCampaignSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UMissionRunSubsystem* Run = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Run->OnMissionStateChanged.AddDynamic(this, &UMissionCampaignSubsystem::HandleMissionStateChanged);
	}
	if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(&InWorld))
	{
		Clock->OnTimeRebased.AddUniqueDynamic(this, &UMissionCampaignSubsystem::HandleClockRebased);
	}
	UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld);
	if (Bus && MakeshiftTag().IsValid())
	{
		TWeakObjectPtr<UMissionCampaignSubsystem> WeakThis(this);
		MakeshiftHandle = Bus->SubscribeNative(MakeshiftTag(), this, [WeakThis](const FEventContext& Context)
		{
			if (UMissionCampaignSubsystem* Self = WeakThis.Get())
			{
				Self->HandleMakeshift(Context);
			}
		});
	}

	const UMissionCampaignSettings* Settings = GetDefault<UMissionCampaignSettings>();
	const FString MapName = UWorld::RemovePIEPrefix(InWorld.GetMapName());
	if (!Campaign && !Settings->DefaultCampaign.IsNull() && (Settings->Maps.IsEmpty() || Settings->Maps.Contains(MapName)))
	{
		StartCampaign(Settings->DefaultCampaign.LoadSynchronous());
	}
}

void UMissionCampaignSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	if (UMissionRunSubsystem* Run = GetMissions())
	{
		Run->OnMissionStateChanged.RemoveDynamic(this, &UMissionCampaignSubsystem::HandleMissionStateChanged);
	}
	if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld()))
	{
		Clock->OnTimeRebased.RemoveDynamic(this, &UMissionCampaignSubsystem::HandleClockRebased);
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(MakeshiftTag(), MakeshiftHandle);
	}
	Super::Deinitialize();
}

// ------------------------------------------------------------------
// Public API
// ------------------------------------------------------------------

void UMissionCampaignSubsystem::StartCampaign(UMissionCampaignDefinition* NewCampaign)
{
	StopCampaign();
	UWorld* World = GetWorld();
	if (!NewCampaign || !World)
	{
		return;
	}
	Campaign = NewCampaign;
	Losses = 0;
	NextOpenTime = Now() + Campaign->FirstDelaySeconds;
	for (const FCampaignNode& Node : Campaign->Nodes)
	{
		FCampaignNodeStatus& Status = Nodes.AddDefaulted_GetRef();
		Status.Id = Node.Id;
		Status.Since = Now();
	}
	LoadMissions();
	World->GetTimerManager().SetTimer(TickHandle, this, &UMissionCampaignSubsystem::TickCampaign, TickSeconds, true);
	UE_LOG(LogMissionCampaign, Log, TEXT("Campaign %s started (%d missions)."), *Campaign->GetName(), Nodes.Num());
}

void UMissionCampaignSubsystem::StopCampaign()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	if (UMissionRunSubsystem* Run = GetMissions())
	{
		for (const UMissionDefinition* Mission : Missions)
		{
			Run->SetMissionNote(Mission, NoteSource, FText::GetEmpty(), {});
		}
	}
	const bool bWasRunning = Campaign != nullptr;
	Campaign = nullptr;
	Nodes.Reset();
	Missions.Reset();
	if (bWasRunning)
	{
		OnNodeChanged.Broadcast(NAME_None, ECampaignNodeState::Locked);
	}
}

void UMissionCampaignSubsystem::LoadMissions()
{
	Missions.Reset();
	for (const FCampaignNode& Node : Campaign->Nodes)
	{
		UMissionDefinition* Mission = Node.Mission.LoadSynchronous();
		if (!Mission)
		{
			UE_LOG(LogMissionCampaign, Warning, TEXT("Campaign %s: node %s has no mission, it is left out."), *Campaign->GetName(), *Node.Id.ToString());
		}
		Missions.Add(Mission);
	}
}

bool UMissionCampaignSubsystem::OpenNode(FName NodeId)
{
	const int32 Index = Campaign ? Campaign->FindNode(NodeId) : INDEX_NONE;
	if (!Nodes.IsValidIndex(Index) || !Missions[Index] || Nodes[Index].State == ECampaignNodeState::Open)
	{
		return false;
	}
	Open(Index, /*bApplyEffects*/ true);
	return true;
}

bool UMissionCampaignSubsystem::LoseNode(FName NodeId)
{
	const int32 Index = Campaign ? Campaign->FindNode(NodeId) : INDEX_NONE;
	if (!Nodes.IsValidIndex(Index) || Nodes[Index].State != ECampaignNodeState::Open)
	{
		return false;
	}
	Lose(Index);
	return true;
}

void UMissionCampaignSubsystem::SetPaused(FName Reason, bool bPaused)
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

int32 UMissionCampaignSubsystem::GetOpenCount() const
{
	int32 Count = 0;
	for (const FCampaignNodeStatus& Node : Nodes)
	{
		Count += Node.State == ECampaignNodeState::Open ? 1 : 0;
	}
	return Count;
}

float UMissionCampaignSubsystem::GetTimeLeft(FName NodeId) const
{
	const int32 Index = Campaign ? Campaign->FindNode(NodeId) : INDEX_NONE;
	if (!Nodes.IsValidIndex(Index) || Nodes[Index].State != ECampaignNodeState::Open || Nodes[Index].bRepaired || GetWindow(Index) <= 0.0)
	{
		return -1.f;
	}
	return static_cast<float>(FMath::Max(0.0, GetTimeLeftOf(Index)));
}

// ------------------------------------------------------------------
// Reading
// ------------------------------------------------------------------

UMissionRunSubsystem* UMissionCampaignSubsystem::GetMissions() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
}

double UMissionCampaignSubsystem::Now() const
{
	if (const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(GetWorld()))
	{
		return Clock->GetGameTimeSeconds();
	}
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

bool UMissionCampaignSubsystem::IsMissionPresent(int32 Index) const
{
	const UMissionRunSubsystem* Run = GetMissions();
	const UMissionDefinition* Mission = Missions[Index];
	return Run && Mission && (Run->IsMissionOffered(Mission) || (Run->IsMissionRunning() && Run->GetActiveMission() == Mission));
}

bool UMissionCampaignSubsystem::IsPlaced(int32 Index) const
{
	const UMissionRunSubsystem* Run = GetMissions();
	return Run && Missions[Index]
		&& (!GetDefault<UMissionCampaignSettings>()->bOnlyPlacedMissions || Run->AreObjectivesPlaced(Missions[Index]));
}

bool UMissionCampaignSubsystem::AreLinksMet(int32 Index) const
{
	for (const FCampaignLink& Link : Campaign->Nodes[Index].After)
	{
		const int32 Other = Campaign->FindNode(Link.Node);
		if (Other == INDEX_NONE || Other == Index)
		{
			continue; // a node taken out of the campaign must not lock the rest
		}
		const FCampaignNodeStatus& Status = Nodes[Other];
		if (Status.Outcome != ECampaignOutcome::None)
		{
			if (Link.Outcome != ECampaignOutcome::None && Link.Outcome != Status.Outcome)
			{
				return false;
			}
			continue;
		}
		// Its turn came but the level does not have it (yet): skipped, as if fixed.
		const bool bSkipped = Status.State == ECampaignNodeState::Waiting && !IsPlaced(Other);
		if (!bSkipped || Link.Outcome == ECampaignOutcome::Lost)
		{
			return false;
		}
	}
	return true;
}

bool UMissionCampaignSubsystem::IsAftermath(int32 Index) const
{
	return Campaign->Nodes[Index].After.ContainsByPredicate([](const FCampaignLink& Link) { return Link.Outcome == ECampaignOutcome::Lost; });
}

bool UMissionCampaignSubsystem::HasUnfixedAftermath(int32 Index) const
{
	if (Nodes[Index].Outcome != ECampaignOutcome::Lost)
	{
		return false;
	}
	const FName Id = Nodes[Index].Id;
	for (int32 Other = 0; Other < Nodes.Num(); ++Other)
	{
		const bool bCausedByIt = Campaign->Nodes[Other].After.ContainsByPredicate([Id](const FCampaignLink& Link)
		{
			return Link.Node == Id && Link.Outcome == ECampaignOutcome::Lost;
		});
		if (bCausedByIt && IsPlaced(Other) && (Nodes[Other].State != ECampaignNodeState::Ended || Nodes[Other].Outcome != ECampaignOutcome::Succeeded))
		{
			return true;
		}
	}
	return false;
}

double UMissionCampaignSubsystem::GetWindow(int32 Index) const
{
	const int32 Returns = FMath::Max(0, Nodes[Index].TimesOpened - 1);
	const double Share = FMath::Max(static_cast<double>(Campaign->MinWindowShare), FMath::Pow(static_cast<double>(Campaign->WindowFactorPerReturn), static_cast<double>(Returns)));
	return Campaign->Nodes[Index].WindowSeconds * Share;
}

double UMissionCampaignSubsystem::GetTimeLeftOf(int32 Index) const
{
	const FCampaignNodeStatus& Status = Nodes[Index];
	return Status.bLastChance ? Status.LastChanceEnd - Now() : GetWindow(Index) - (Now() - Status.Since);
}

// ------------------------------------------------------------------
// Every second
// ------------------------------------------------------------------

void UMissionCampaignSubsystem::TickCampaign()
{
	const UMissionCampaignDefinition* Current = Campaign;
	if (!Current || !GetMissions())
	{
		return;
	}
	AdoptMissions();
	// An effect or a listener may stop or change the campaign: check at every step.
	for (int32 Index = 0; Campaign == Current && Index < Nodes.Num(); ++Index)
	{
		if (!Missions[Index])
		{
			continue;
		}
		if (Nodes[Index].State == ECampaignNodeState::Open)
		{
			UpdateOpenNode(Index);
		}
		else
		{
			UpdateClosedNode(Index);
		}
	}
	if (Campaign == Current && PauseReasons.IsEmpty() && Now() >= NextOpenTime)
	{
		OpenNext();
	}
}

void UMissionCampaignSubsystem::AdoptMissions()
{
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		if (Nodes[Index].State != ECampaignNodeState::Open && IsMissionPresent(Index))
		{
			Open(Index, /*bApplyEffects*/ false);
		}
	}
}

void UMissionCampaignSubsystem::UpdateOpenNode(int32 Index)
{
	UMissionRunSubsystem* Run = GetMissions();
	FCampaignNodeStatus& Status = Nodes[Index];
	UMissionDefinition* Mission = Missions[Index];

	if (!IsMissionPresent(Index))
	{
		if (!Status.bMissionSeen)
		{
			// The effects started a problem that brings its mission, or did not: offer it ourselves then.
			Status.bMissionSeen = true;
			if (GetDefault<UMissionCampaignSettings>()->bStartWhenIdle && !Run->IsMissionRunning())
			{
				Run->StartMission(Mission);
			}
			else
			{
				Run->OfferMission(Mission);
			}
			return;
		}
		Status.MissingFor += TickSeconds;
		if (Status.MissingFor >= MissingGrace)
		{
			// Gone for good. Failed and nobody brings it back = lost. Else someone fixed the problem.
			if (Status.bLastRunFailed && !Status.bRepaired)
			{
				Lose(Index);
			}
			else
			{
				End(Index, ECampaignOutcome::Succeeded);
			}
		}
		return;
	}
	Status.bMissionSeen = true;
	Status.bLastRunFailed = false;
	Status.MissingFor = 0.f;

	if (!Status.bRepaired && GetWindow(Index) > 0.0)
	{
		const double Left = GetTimeLeftOf(Index);
		if (Left <= 0.0)
		{
			// The player, or a team sent for it: lost right under them would be unfair.
			const bool bPlayerOnTheWay = Run->GetActiveMission() == Mission && Run->GetState() == EMissionRunState::Outbound;
			const bool bOnTheWay = bPlayerOnTheWay || Run->IsHelpOnTheWay(Mission);
			if (!bOnTheWay || Status.bLastChance || Campaign->LastChanceSeconds <= 0.f)
			{
				Lose(Index);
				return;
			}
			Status.bLastChance = true;
			Status.bClosingSaid = true;
			Status.LastChanceEnd = Now() + Campaign->LastChanceSeconds;
			if (bPlayerOnTheWay)
			{
				PlayLine(Index, Campaign->Nodes[Index].LastChanceCue); // "you are nearly there"
			}
			Publish(MissionCampaignTags::Event_Campaign_LastChance, Index);
		}
		else if (!Status.bClosingSaid && Left <= GetWindow(Index) * Campaign->ClosingShare)
		{
			Status.bClosingSaid = true;
			PlayLine(Index, Campaign->Nodes[Index].ClosingCue);
			Publish(MissionCampaignTags::Event_Campaign_Closing, Index);
		}
	}
	UpdateNote(Index);
}

void UMissionCampaignSubsystem::UpdateClosedNode(int32 Index)
{
	FCampaignNodeStatus& Status = Nodes[Index];
	const FCampaignNode& Node = Campaign->Nodes[Index];
	switch (Status.State)
	{
	case ECampaignNodeState::Locked:
		if (AreLinksMet(Index))
		{
			Status.State = ECampaignNodeState::Waiting;
			Status.Since = Now();
		}
		break;

	case ECampaignNodeState::Ended:
		if (Status.bWillRelapse && Now() >= Status.RelapseTime && PauseReasons.IsEmpty())
		{
			// Not a new problem: it does not wait for its turn.
			Open(Index, /*bApplyEffects*/ true);
			PlayLine(Index, Node.RelapseCue);
			Publish(MissionCampaignTags::Event_Campaign_Relapsed, Index);
		}
		else if (!Status.bWillRelapse && Node.RepeatAfterSeconds > 0.f && Now() - Status.Since >= Node.RepeatAfterSeconds && !HasUnfixedAftermath(Index))
		{
			// An aftermath only comes back with a new loss, or while it is not fixed.
			if (!IsAftermath(Index) || Status.Outcome == ECampaignOutcome::Lost)
			{
				Status.State = ECampaignNodeState::Waiting;
				Status.Since = Now();
			}
		}
		break;

	default:
		break;
	}
}

void UMissionCampaignSubsystem::OpenNext()
{
	if (GetOpenCount() >= FMath::Max(1, Campaign->MaxOpen))
	{
		return; // opens as soon as one of them ends
	}
	int32 Best = INDEX_NONE;
	auto Rank = [this](int32 Index)
	{
		// Aftermaths first, then the ones never seen, then the nearest.
		return (IsAftermath(Index) ? 0 : 1000000) + FMath::Min(Nodes[Index].TimesOpened, 99) * 1000 + FMath::Clamp(Campaign->Nodes[Index].Depth, 0, 999);
	};
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FCampaignNodeStatus& Status = Nodes[Index];
		if (Status.State == ECampaignNodeState::Waiting && Missions[Index]
			&& Now() - Status.Since >= Campaign->Nodes[Index].DelaySeconds
			&& IsPlaced(Index)
			&& (Best == INDEX_NONE || Rank(Index) < Rank(Best)))
		{
			Best = Index;
		}
	}
	// Not on top of something else (asked again every second).
	if (Best != INDEX_NONE && UGameplayBeatSubsystem::GetWait(this, TEXT("Problem"), TEXT("Campaign")) <= 0.f)
	{
		UGameplayBeatSubsystem::Report(this, TEXT("Problem"), TEXT("Campaign"));
		Open(Best, /*bApplyEffects*/ true);
	}
}

// ------------------------------------------------------------------
// Changes
// ------------------------------------------------------------------

void UMissionCampaignSubsystem::Open(int32 Index, bool bApplyEffects)
{
	FCampaignNodeStatus& Status = Nodes[Index];
	const UMissionRunSubsystem* Run = GetMissions();
	Status.State = ECampaignNodeState::Open;
	// A problem that came by itself may be older than this.
	Status.Since = Now() - (Run ? Run->GetTimeSinceProblem(Missions[Index]) : 0.0);
	++Status.TimesOpened;
	Status.bWillRelapse = false;
	Status.bMakeshift = false;
	Status.bRepaired = false;
	Status.bClosingSaid = false;
	Status.bLastChance = false;
	Status.bMissionSeen = false;
	Status.bLastRunFailed = false;
	Status.MissingFor = 0.f;

	const double Interval = FMath::Max(static_cast<double>(Campaign->MinIntervalSeconds),
		Campaign->IntervalSeconds * FMath::Pow(static_cast<double>(Campaign->IntervalFactorPerLoss), static_cast<double>(Losses)));
	NextOpenTime = Now() + Interval;
	UE_LOG(LogMissionCampaign, Log, TEXT("%s opened%s, next problem in %.0f s."), *Status.Id.ToString(), bApplyEffects ? TEXT("") : TEXT(" by itself"), Interval);

	const FName Id = Status.Id;
	if (bApplyEffects)
	{
		ApplyEffects(Campaign->Nodes[Index].OpenedEffects);
	}
	Publish(MissionCampaignTags::Event_Campaign_Opened, Index);
	OnNodeChanged.Broadcast(Id, ECampaignNodeState::Open);
}

void UMissionCampaignSubsystem::End(int32 Index, ECampaignOutcome Outcome)
{
	FCampaignNodeStatus& Status = Nodes[Index];
	Status.State = ECampaignNodeState::Ended;
	Status.Outcome = Outcome;
	Status.Since = Now();
	Status.bWillRelapse = Outcome == ECampaignOutcome::Succeeded && Status.bMakeshift;
	if (Status.bWillRelapse)
	{
		Status.RelapseTime = Now() + RandomIn(Campaign->MakeshiftHoldSeconds);
	}
	OpenNoLaterThan(Now() + RandomIn(Campaign->BreathSeconds));
	NextOpenTime = FMath::Max(NextOpenTime, Now() + Campaign->AftermathSeconds); // late or not, never in the same second
	UE_LOG(LogMissionCampaign, Log, TEXT("%s ended: %s%s."), *Status.Id.ToString(), Outcome == ECampaignOutcome::Lost ? TEXT("lost") : TEXT("fixed"),
		Status.bWillRelapse ? TEXT(", but it will not last") : TEXT(""));

	if (UMissionRunSubsystem* Run = GetMissions())
	{
		Run->SetMissionNote(Missions[Index], NoteSource, FText::GetEmpty(), {});
	}
	const FName Id = Status.Id;
	const bool bLost = Outcome == ECampaignOutcome::Lost;
	ApplyEffects(bLost ? Campaign->Nodes[Index].LostEffects : Campaign->Nodes[Index].SucceededEffects);
	Publish(bLost ? MissionCampaignTags::Event_Campaign_Lost : MissionCampaignTags::Event_Campaign_Succeeded, Index);
	OnNodeChanged.Broadcast(Id, ECampaignNodeState::Ended);
}

void UMissionCampaignSubsystem::Lose(int32 Index)
{
	const UMissionCampaignDefinition* Current = Campaign;
	UMissionDefinition* Mission = Missions[Index];
	++Losses;
	End(Index, ECampaignOutcome::Lost); // first: the mission's failure must find the node already closed
	if (Campaign != Current)
	{
		return;
	}
	if (UMissionRunSubsystem* Run = GetMissions())
	{
		Run->LoseMission(Mission);
	}
	if (Campaign != Current)
	{
		return;
	}
	PlayLine(Index, Campaign->Nodes[Index].LostCue);

	// What it causes, even if it already happened once.
	const FName Id = Nodes[Index].Id;
	for (int32 Other = 0; Other < Nodes.Num(); ++Other)
	{
		const bool bCausedByIt = Campaign->Nodes[Other].After.ContainsByPredicate([Id](const FCampaignLink& Link)
		{
			return Link.Node == Id && Link.Outcome == ECampaignOutcome::Lost;
		});
		if (bCausedByIt && Nodes[Other].State != ECampaignNodeState::Open && AreLinksMet(Other))
		{
			Nodes[Other].State = ECampaignNodeState::Waiting;
			Nodes[Other].Since = Now();
			OpenNoLaterThan(Now() + Campaign->AftermathSeconds);
		}
	}
}

void UMissionCampaignSubsystem::OpenNoLaterThan(double Time)
{
	NextOpenTime = FMath::Min(NextOpenTime, Time);
}

void UMissionCampaignSubsystem::ApplyEffects(const TArray<TObjectPtr<UCampaignEffect>>& Effects) const
{
	UWorld* World = GetWorld();
	const TArray<TObjectPtr<UCampaignEffect>> Copy = Effects; // an effect may end the campaign
	for (const UCampaignEffect* Effect : Copy)
	{
		if (Effect && World) // null: the plugin of the effect is disabled
		{
			Effect->Apply(*World);
		}
	}
}

void UMissionCampaignSubsystem::PlayLine(int32 Index, const FMissionCue& Cue) const
{
	UMissionRunSubsystem* Run = GetMissions();
	if (Run && Missions.IsValidIndex(Index) && (!Cue.Subtitle.IsEmpty() || Cue.Voice || Cue.PowerCutZone.IsValid() || Cue.PowerRestoreZone.IsValid() || Cue.CueTag.IsValid()))
	{
		Run->PlayCue(Missions[Index], Cue);
	}
}

void UMissionCampaignSubsystem::UpdateNote(int32 Index) const
{
	UMissionRunSubsystem* Run = GetMissions();
	const FCampaignNodeStatus& Status = Nodes[Index];
	FText Time;
	TArray<FText> Lines;
	if (!Status.bRepaired && GetWindow(Index) > 0.0)
	{
		// Broad on purpose: a feeling of urgency, not a countdown.
		const double Left = GetTimeLeftOf(Index);
		if (Status.bLastChance)
		{
			Time = GameText::Get(TEXT("MissionCampaign.LastChance"), LOCTEXT("LastChance", "GIVING WAY"));
		}
		else if (Left <= 300.0)
		{
			Time = GameText::Get(TEXT("MissionCampaign.VerySoon"), LOCTEXT("VerySoon", "LESS THAN 5 MIN"));
		}
		else if (Left <= 600.0)
		{
			Time = GameText::Get(TEXT("MissionCampaign.Soon"), LOCTEXT("Soon", "LESS THAN 10 MIN"));
		}
		else
		{
			Time = GameText::Get(TEXT("MissionCampaign.Holding"), LOCTEXT("Holding", "HOLDING"));
		}
		if (!Campaign->Nodes[Index].Stake.IsEmpty())
		{
			Lines.Add(Campaign->Nodes[Index].Stake);
		}
	}
	Run->SetMissionNote(Missions[Index], NoteSource, Time, Lines);
}

void UMissionCampaignSubsystem::Publish(const FGameplayTag& EventTag, int32 Index) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld());
	if (Bus && Nodes.IsValidIndex(Index)) // a listener may have stopped the campaign
	{
		FGameplayTagContainer Tags;
		if (Missions[Index] && Missions[Index]->MissionTag.IsValid())
		{
			Tags.AddTag(Missions[Index]->MissionTag);
		}
		Bus->PublishEventWithDetails(EventTag, nullptr, Tags, static_cast<float>(Nodes[Index].TimesOpened), Nodes[Index].Id);
	}
}

// ------------------------------------------------------------------
// Heard
// ------------------------------------------------------------------

void UMissionCampaignSubsystem::HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState)
{
	const int32 Index = Mission ? Missions.IndexOfByKey(Mission) : INDEX_NONE;
	if (!Nodes.IsValidIndex(Index) || Nodes[Index].State != ECampaignNodeState::Open)
	{
		return;
	}
	switch (NewState)
	{
	case EMissionRunState::Returning:
		Nodes[Index].bRepaired = true;
		break;
	case EMissionRunState::Succeeded:
		End(Index, ECampaignOutcome::Succeeded);
		break;
	case EMissionRunState::Failed:
	case EMissionRunState::Aborted:
		// Back on the dashboard while its problem lasts, or gone: the next ticks tell.
		Nodes[Index].bMissionSeen = true;
		Nodes[Index].bLastRunFailed = NewState == EMissionRunState::Failed;
		break;
	default:
		break;
	}
}

void UMissionCampaignSubsystem::HandleMakeshift(const FEventContext& Context)
{
	const UMissionRunSubsystem* Run = GetMissions();
	const UMissionDefinition* Mission = Run && Run->IsMissionRunning() ? Run->GetActiveMission() : nullptr;
	const int32 Index = Mission ? Missions.IndexOfByKey(Mission) : INDEX_NONE;
	if (Nodes.IsValidIndex(Index) && Context.AdditionalTags.HasAnyExact(Mission->GetRequiredObjectives()))
	{
		Nodes[Index].bMakeshift = true;
	}
}

void UMissionCampaignSubsystem::HandleClockRebased(double Delta)
{
	NextOpenTime += Delta;
	for (FCampaignNodeStatus& Status : Nodes)
	{
		Status.Since += Delta;
		Status.RelapseTime += Delta;
		Status.LastChanceEnd += Delta;
	}
}

// ------------------------------------------------------------------
// Save
// ------------------------------------------------------------------

FMissionCampaignSaveData UMissionCampaignSubsystem::GetSaveData() const
{
	FMissionCampaignSaveData Data;
	Data.Campaign = Campaign.Get();
	Data.NextOpenIn = NextOpenTime - Now();
	Data.Losses = Losses;
	Data.Nodes = Nodes;
	for (FCampaignNodeStatus& Status : Data.Nodes)
	{
		Status.Since -= Now();
		Status.RelapseTime -= Now();
		Status.LastChanceEnd -= Now();
	}
	return Data;
}

void UMissionCampaignSubsystem::RestoreSaveData(const FMissionCampaignSaveData& Data)
{
	UMissionCampaignDefinition* Saved = Data.Campaign.LoadSynchronous();
	if (!Saved)
	{
		StopCampaign();
		return;
	}
	StartCampaign(Saved);
	NextOpenTime = Now() + Data.NextOpenIn;
	Losses = Data.Losses;
	// By id: nodes added to the campaign since the save start from scratch.
	for (const FCampaignNodeStatus& Status : Data.Nodes)
	{
		const int32 Index = Campaign->FindNode(Status.Id);
		if (Nodes.IsValidIndex(Index))
		{
			Nodes[Index] = Status;
			Nodes[Index].Since += Now();
			Nodes[Index].RelapseTime += Now();
			Nodes[Index].LastChanceEnd += Now();
			// If no save brought its mission back, it is offered again instead of passing for fixed.
			Nodes[Index].bMissionSeen = false;
		}
	}
	OnNodeChanged.Broadcast(NAME_None, ECampaignNodeState::Locked);
}

#undef LOCTEXT_NAMESPACE
