// UDispatchSubsystem: Mission simulation: stages, events, work, end.
#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchSubsystemPrivate.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Dispatch/Agents/DispatchAgentComponent.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Map/DispatchMissionSiteActor.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/Missions/DispatchMissionEvent.h"
#include "DispatchModule.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "StructUtils/InstancedStruct.h"

#define LOCTEXT_NAMESPACE "Dispatch"

// =============================================================================================
// Missions: simulation

EDispatchStageFlags UDispatchSubsystem::StageOf(EDispatchMissionState State) const
{
	switch (State)
	{
	case EDispatchMissionState::Accepted:
	case EDispatchMissionState::Traveling: return EDispatchStageFlags::Travel;
	case EDispatchMissionState::Working: return EDispatchStageFlags::Work;
	case EDispatchMissionState::Returning: return EDispatchStageFlags::Return;
	default: return EDispatchStageFlags::None;
	}
}

float UDispatchSubsystem::RollStageDuration(const FDispatchActiveMission& Mission, EDispatchMissionState State) const
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const UDispatchMissionDefinition* Def = Mission.definition;
	FRandomStream Rng(HashCombine(GetTypeHash(Mission.seed), GetTypeHash(static_cast<int32>(State) * 97 + Mission.firedEventIds.Num())));

	FVector2D Range(1.f, 1.f);
	const bool bTravel = State == EDispatchMissionState::Traveling || State == EDispatchMissionState::Returning;
	if (Def)
	{
		if (bTravel && Def->bScaleTravelWithZoneDistance && Mission.target.TravelCost > 0.f)
		{
			const float Base = Mission.target.TravelCost * Settings->SecondsPerTravelCostUnit;
			Range = FVector2D(Base * (1.f - Settings->TravelTimeJitter01), Base * (1.f + Settings->TravelTimeJitter01));
		}
		else if (State == EDispatchMissionState::Traveling)
		{
			Range = Def->travelDurationRangeSec;
		}
		else if (State == EDispatchMissionState::Working)
		{
			Range = Def->workDurationRangeSec;
		}
		else if (State == EDispatchMissionState::Returning)
		{
			Range = Def->returnDurationRangeSec;
		}
	}
	if (State == EDispatchMissionState::Accepted)
	{
		return 0.f;
	}

	float Duration = DispatchPrivate::RandIn(Rng, Range.X, Range.Y);
	if (State == EDispatchMissionState::Returning)
	{
		// Carrying the wounded slows everyone down.
		float WorstHealth = 1.f;
		for (const FName& Id : Mission.activeAgentIds)
		{
			if (const FDispatchAgentState* Agent = FindAgent(Id))
			{
				WorstHealth = FMath::Min(WorstHealth, Agent->Health01);
			}
		}
		Duration *= 1.f + Settings->WoundedReturnSlowdown01 * (1.f - WorstHealth);
	}
	if (bTravel)
	{
		// A faster way there (the metro, a shortcut), given by a bridge.
		Duration *= GetTravelTimeMultiplier(Mission.target.Zone);
	}
	if (CrewService)
	{
		Duration *= FMath::Clamp(CrewService->GetDurationMultiplier(Mission, State), 0.25f, 4.f);
	}
	return FMath::Max(0.1f, Duration);
}

void UDispatchSubsystem::SetCrewSuccessModifier(FName Source, float Delta01, const FText& Label)
{
	if (Source.IsNone())
	{
		return;
	}
	if (FMath::IsNearlyZero(Delta01, 0.001f))
	{
		CrewSuccessModifiers.Remove(Source);
		return;
	}
	CrewSuccessModifiers.Add(Source, TPair<FText, float>(Label, Delta01));
}

void UDispatchSubsystem::SetTravelTimeMultiplier(FName Source, FGameplayTag Zone, float Multiplier)
{
	if (Source.IsNone() || !Zone.IsValid())
	{
		return;
	}
	if (FMath::IsNearlyEqual(Multiplier, 1.f) || Multiplier <= 0.f)
	{
		if (TMap<FGameplayTag, float>* Zones = TravelMultipliers.Find(Source))
		{
			Zones->Remove(Zone);
			if (Zones->Num() == 0)
			{
				TravelMultipliers.Remove(Source);
			}
		}
		return;
	}
	TravelMultipliers.FindOrAdd(Source).Add(Zone, Multiplier);
}

void UDispatchSubsystem::ClearTravelTimeMultipliers(FName Source)
{
	TravelMultipliers.Remove(Source);
}

float UDispatchSubsystem::GetTravelTimeMultiplier(FGameplayTag Zone) const
{
	if (!Zone.IsValid())
	{
		return 1.f;
	}
	// Two faster ways (the metro, shortcuts) are a choice, not a sum: the team takes the best one.
	float Fastest = 1.f;
	float Slowdown = 1.f;
	for (const TPair<FName, TMap<FGameplayTag, float>>& Source : TravelMultipliers)
	{
		// Most specific zone of this source that reaches Zone (Zone.Food reaches Zone.Food.Kitchen).
		int32 BestDepth = -1;
		float Best = 1.f;
		for (const TPair<FGameplayTag, float>& Entry : Source.Value)
		{
			if (Zone.MatchesTag(Entry.Key))
			{
				const int32 Depth = Entry.Key.GetGameplayTagParents().Num();
				if (Depth > BestDepth)
				{
					BestDepth = Depth;
					Best = Entry.Value;
				}
			}
		}
		if (Best < 1.f)
		{
			Fastest = FMath::Min(Fastest, Best);
		}
		else
		{
			Slowdown *= Best;
		}
	}
	return FMath::Max(0.05f, Fastest * Slowdown);
}

FName UDispatchSubsystem::EventIdOf(const UDispatchMissionEvent* Event, int32 Index) const
{
	if (Event && !Event->EventId.IsNone())
	{
		return Event->EventId;
	}
	return FName(*FString::Printf(TEXT("Event%d"), Index));
}

void UDispatchSubsystem::RollStageEvents(FDispatchActiveMission& Mission, EDispatchStageFlags Stage)
{
	const UDispatchMissionDefinition* Def = Mission.definition;
	if (!Def || Stage == EDispatchStageFlags::None)
	{
		return;
	}

	FDispatchEventChanceInputs Inputs;
	Inputs.Mission = &Mission;
	Inputs.ZoneDanger01 = ZoneService ? ZoneService->GetZoneDanger(Mission.target) : Mission.target.Danger01;
	Inputs.TeamCombatPower01 = GetTeamCombatPower(Mission.activeAgentIds);
	Inputs.TeamTraits = GetTeamTraits(Mission.activeAgentIds);
	const TArray<FName> Team = Mission.activeAgentIds;
	Inputs.BestTeamSkill10 = [this, Team](EDispatchMissionSkill Skill) { return GetBestTeamSkill(Team, Skill); };

	FRandomStream Rng(HashCombine(GetTypeHash(Mission.seed), GetTypeHash(static_cast<int32>(Stage) * 7919 + Mission.firedEventIds.Num() * 31)));

	for (int32 i = 0; i < Def->events.Num(); ++i)
	{
		const UDispatchMissionEvent* Event = Def->events[i];
		if (!Event || !Event->HappensInStage(Stage))
		{
			continue;
		}
		if (Event->bOncePerMission && Mission.firedEventIds.Contains(EventIdOf(Event, i)))
		{
			continue;
		}
		if (!Event->CanHappen(Inputs))
		{
			continue;
		}
		const float Chance = Event->ComputeChance(Inputs);
		if (Rng.FRand() < Chance)
		{
			FDispatchPendingEvent& Pending = Mission.pendingEvents.AddDefaulted_GetRef();
			Pending.EventIndex = i;
			Pending.TriggerAtStageTime = Rng.FRandRange(0.15f, 0.85f) * Mission.stageDuration;
		}
	}
	Mission.pendingEvents.Sort([](const FDispatchPendingEvent& A, const FDispatchPendingEvent& B)
	{
		return A.TriggerAtStageTime < B.TriggerAtStageTime;
	});
}

void UDispatchSubsystem::SetMissionState(FDispatchActiveMission& Mission, EDispatchMissionState NewState)
{
	Mission.state = NewState;
	Mission.stageTime = 0.f;
	Mission.stageProgress01 = 0.f;
	Mission.stageDuration = RollStageDuration(Mission, NewState);
	Mission.pendingEvents.Reset();
	RollStageEvents(Mission, StageOf(NewState));

	// Copy: listeners may add missions and reallocate the array.
	const FGuid Id = Mission.missionId;
	OnMissionStateChanged.Broadcast(Id, NewState);
}

void UDispatchSubsystem::TickMissions(float DeltaSeconds)
{
	// Index loop: missions can be added while we iterate (they are simply ticked next frame or now).
	for (int32 i = 0; i < Missions.Num(); ++i)
	{
		if (Missions[i].IsFinished())
		{
			continue;
		}
		const FGuid Id = Missions[i].missionId;

		float Progress = 0.f;
		TArray<int32> DueEvents;
		EDispatchStageFlags Stage = EDispatchStageFlags::None;
		{
			FDispatchActiveMission& M = Missions[i];
			M.stageTime += DeltaSeconds;
			M.stageProgress01 = M.stageDuration > 0.f ? FMath::Clamp(M.stageTime / M.stageDuration, 0.f, 1.f) : 1.f;
			Progress = M.stageProgress01;
			Stage = StageOf(M.state);
			while (M.pendingEvents.Num() > 0 && M.pendingEvents[0].TriggerAtStageTime <= M.stageTime)
			{
				DueEvents.Add(M.pendingEvents[0].EventIndex);
				M.pendingEvents.RemoveAt(0);
			}
		}
		OnMissionProgress.Broadcast(Id, Progress);

		for (const int32 EventIndex : DueEvents)
		{
			FireEvent(Id, EventIndex, Stage);
		}

		FDispatchActiveMission* M = FindMissionMutable(Id);
		if (!M || M->IsFinished() || M->stageTime < M->stageDuration)
		{
			continue;
		}

		switch (M->state)
		{
		case EDispatchMissionState::Accepted:
		case EDispatchMissionState::Traveling:
		{
			SetMissionState(*M, EDispatchMissionState::Working);
			FRandomStream Rng = MakeRng(GetTypeHash(Id) + 1);
			if (const FDispatchActiveMission* Now = FindMissionMutable(Id))
			{
				SayLine(Id, Now->activeAgentIds.Num() > 0 ? Now->activeAgentIds[0] : NAME_None, GetRadioLines()->Arrival, Rng, DispatchTags::Log_Radio);
			}
			CheckTeamNerve(Id, /*bCanFlee*/ true);
			break;
		}
		case EDispatchMissionState::Working:
			ResolveWork(*M);
			if (FDispatchActiveMission* Now = FindMissionMutable(Id))
			{
				if (!Now->IsFinished())
				{
					SetMissionState(*Now, EDispatchMissionState::Returning);
					CheckTeamNerve(Id, /*bCanFlee*/ false);
				}
			}
			break;
		case EDispatchMissionState::Returning:
			FinishMission(Id);
			break;
		default:
			break;
		}
	}

	CleanupFinishedMissions();
}

void UDispatchSubsystem::CleanupFinishedMissions()
{
	Missions.RemoveAll([this](const FDispatchActiveMission& M)
	{
		return M.IsFinished() && M.finishedTime >= 0.0 && ElapsedSeconds - M.finishedTime > DispatchPrivate::FinishedMissionLingerSec;
	});
}

void UDispatchSubsystem::FireEvent(const FGuid& MissionId, int32 EventIndex, EDispatchStageFlags Stage)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || !M->definition || !M->definition->events.IsValidIndex(EventIndex))
	{
		return;
	}
	const UDispatchMissionEvent* Event = M->definition->events[EventIndex];
	if (!Event)
	{
		return;
	}
	const FName EventId = EventIdOf(Event, EventIndex);
	if (Event->bOncePerMission && M->firedEventIds.Contains(EventId))
	{
		return;
	}
	M->firedEventIds.Add(EventId);

	FRandomStream Rng(HashCombine(GetTypeHash(M->seed), GetTypeHash(EventId)) + M->firedEventIds.Num());

	// Who is hit.
	TArray<FName> Targets;
	const TArray<FName> Team = M->activeAgentIds;
	if (Team.Num() == 0)
	{
		return;
	}
	switch (Event->Target)
	{
	case EDispatchEventTarget::WholeTeam:
		Targets = Team;
		break;
	case EDispatchEventTarget::WeakestAgent:
	{
		FName Weakest = Team[0];
		float Lowest = 2.f;
		for (const FName& Id : Team)
		{
			const FDispatchAgentState* Agent = FindAgent(Id);
			if (Agent && Agent->Health01 < Lowest)
			{
				Lowest = Agent->Health01;
				Weakest = Id;
			}
		}
		Targets.Add(Weakest);
		break;
	}
	case EDispatchEventTarget::MostSkilledAgent:
	{
		FName Best = Team[0];
		float Highest = -1.f;
		for (const FName& Id : Team)
		{
			const float Skill = GetEffectiveSkill10(Id, Event->MitigatingSkill);
			if (Skill > Highest)
			{
				Highest = Skill;
				Best = Id;
			}
		}
		Targets.Add(Best);
		break;
	}
	case EDispatchEventTarget::RandomAgent:
	default:
		Targets.Add(Team[Rng.RandRange(0, Team.Num() - 1)]);
		break;
	}

	const FGameplayTag Kind = Event->LogKind.IsValid() ? Event->LogKind : DispatchTags::Log_Radio;
	SayLine(MissionId, Targets[0], Event->RadioLines, Rng, Kind);

	bApplyingEffects = true;
	if (Event->bIsCombatEncounter)
	{
		for (const FName& Id : Team)
		{
			WearAgentGear(Id, -1.f, /*bWeaponsOnly*/ true, Rng);
		}
	}

	FDispatchEffectContext Context;
	Context.Dispatch = this;
	Context.MissionId = MissionId;
	Context.TargetAgents = Targets;
	Context.Rng = &Rng;
	Context.Stage = Stage;
	Context.EventId = EventId;
	for (const UDispatchMissionEffect* Effect : Event->Effects)
	{
		if (Effect)
		{
			Effect->Apply(Context);
		}
	}
	bApplyingEffects = false;

	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s: event %s"), *MissionId.ToString(), *EventId.ToString());
	CheckWipeout(MissionId);
}

void UDispatchSubsystem::ResolveWork(FDispatchActiveMission& InMission)
{
	const FGuid Id = InMission.missionId;
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const UDispatchMissionDefinition* Def = InMission.definition;
	if (!Def)
	{
		InMission.outcome = EDispatchMissionOutcome::Failure;
		return;
	}
	if (InMission.outcome != EDispatchMissionOutcome::None)
	{
		// Already decided (the team turned back).
		return;
	}

	FDispatchMissionSuccessBreakdown Breakdown;
	const FDispatchMissionSuccessModel& Model = Def->successModel;
	float Chance = ComputeSuccessChance(Def, InMission.difficulty, InMission.target, InMission.activeAgentIds, Breakdown) + InMission.successModifier01;
	Chance = FMath::Clamp(Chance, FMath::Min(Model.clampMin01, Model.clampMax01), FMath::Max(Model.clampMin01, Model.clampMax01));
	InMission.successChance01 = Chance;

	FRandomStream Rng(HashCombine(GetTypeHash(InMission.seed), 424242u));
	const float Roll = Rng.FRand();
	EDispatchMissionOutcome Outcome = EDispatchMissionOutcome::Failure;
	if (Roll < Chance)
	{
		Outcome = EDispatchMissionOutcome::Success;
	}
	else if (Roll < Chance + Settings->PartialSuccessBand01)
	{
		Outcome = EDispatchMissionOutcome::Partial;
	}
	InMission.outcome = Outcome;

	const float Multiplier = DispatchPrivate::OutcomeHaulMultiplier(Outcome, Settings);
	const FDispatchMissionTarget Target = InMission.target;
	const TArray<FName> Team = InMission.activeAgentIds;
	const FDispatchMissionDifficulty Difficulty = InMission.difficulty;
	// From here on, InMission may be invalidated by listeners: use Id.

	bool bZoneAlmostEmpty = false;
	float Collected = 0.f;
	if (Multiplier > 0.f && Target.Resource.IsValid())
	{
		const float Wanted = GetTeamCarryCapacity(Team) * Def->haulMultiplier * Multiplier;
		Collected = ZoneService ? ZoneService->CollectResource(Target, Target.Resource, Wanted) : Wanted;
		if (Collected > 0.f)
		{
			FDispatchHaulEntry Haul;
			Haul.Resource = Target.Resource;
			Haul.Amount = Collected;
			AddHaul(Id, Haul);
		}
		bZoneAlmostEmpty = Collected < Wanted * 0.5f;
	}

	if (Multiplier > 0.f)
	{
		for (const FDispatchRewardEntry& Reward : Def->rewards)
		{
			if (Outcome == EDispatchMissionOutcome::Partial && !Reward.bGrantedOnPartial)
			{
				continue;
			}
			if (Rng.FRand() <= Reward.Chance01)
			{
				GrantReward(Id, Reward, Outcome == EDispatchMissionOutcome::Partial ? 0.5f : 1.f, Rng);
			}
		}

		if (ZoneService && Def->bonusFindAmount > 0.f && Rng.FRand() < Difficulty.lootChance10 / 10.f)
		{
			FDispatchHaulEntry Bonus;
			if (ZoneService->CollectBonusFind(Target, Rng.RandHelper(MAX_int32), Def->bonusFindAmount, Bonus))
			{
				AddHaul(Id, Bonus);
			}
		}
	}

	const FName Speaker = Team.Num() > 0 ? Team[0] : NAME_None;
	if (bZoneAlmostEmpty)
	{
		SayLine(Id, Speaker, GetRadioLines()->ZoneEmpty, Rng, DispatchTags::Log_Radio, Collected);
	}
	const UDispatchRadioLines* Lines = GetRadioLines();
	const TArray<FDispatchRadioLine>& OutcomeLines = Outcome == EDispatchMissionOutcome::Success ? Lines->WorkSuccess
		: (Outcome == EDispatchMissionOutcome::Partial ? Lines->WorkPartial : Lines->WorkFailure);
	SayLine(Id, Speaker, OutcomeLines, Rng, DispatchTags::Log_Radio, Collected);

	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s work done: chance %.0f%%, roll %.2f -> %s, %.1f %s"),
		*Id.ToString(), Chance * 100.f, Roll, *UEnum::GetValueAsString(Outcome), Collected, *Target.Resource.ToString());
}

void UDispatchSubsystem::CheckWipeout(const FGuid& MissionId)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || M->activeAgentIds.Num() > 0)
	{
		return;
	}
	M->outcome = EDispatchMissionOutcome::Wipeout;
	FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + 7);
	SayLine(MissionId, NAME_None, GetRadioLines()->SignalLost, Rng, DispatchTags::Log_Alert);
	FinishMission(MissionId);
}

void UDispatchSubsystem::FinishMission(const FGuid& MissionId)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished())
	{
		return;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	if (M->activeAgentIds.Num() == 0)
	{
		M->outcome = EDispatchMissionOutcome::Wipeout;
	}
	else if (M->outcome == EDispatchMissionOutcome::None)
	{
		M->outcome = EDispatchMissionOutcome::Failure;
	}
	const EDispatchMissionOutcome Outcome = M->outcome;
	const bool bSuccess = Outcome == EDispatchMissionOutcome::Success || Outcome == EDispatchMissionOutcome::Partial;

	// Report (copy everything we need before any broadcast).
	FDispatchMissionReport Report;
	Report.MissionId = MissionId;
	Report.Definition = M->definition.Get();
	Report.Target = M->target;
	Report.Outcome = Outcome;
	Report.AgentIds = M->agentIds;
	Report.Haul = Outcome == EDispatchMissionOutcome::Wipeout ? TArray<FDispatchHaulEntry>() : M->haul;
	Report.FinishedTime = ElapsedSeconds;
	for (int32 i = FMath::Max(0, M->log.Num() - DispatchPrivate::MaxReportLog); i < M->log.Num(); ++i)
	{
		Report.Log.Add(M->log[i]);
	}
	const TArray<FName> Returning = M->activeAgentIds;
	const UDispatchMissionDefinition* Def = M->definition;
	const FGameplayTag Zone = M->target.Zone;
	M->finishedTime = ElapsedSeconds;

	for (const FName& Id : M->agentIds)
	{
		FDispatchCasualty Casualty;
		if (const FDispatchCasualty* Known = M->casualties.FindByPredicate([&](const FDispatchCasualty& C) { return C.AgentId == Id; }))
		{
			Casualty = *Known;
		}
		Casualty.AgentId = Id;
		if (const FDispatchAgentState* Agent = FindAgent(Id))
		{
			Casualty.Status = Returning.Contains(Id)
				? (Agent->Health01 < Settings->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available)
				: Agent->Status;
		}
		Report.Casualties.Add(Casualty);
	}

	if (bSuccess && Def && !Def->bRepeatable)
	{
		CompletedOnce.AddUnique(TSoftObjectPtr<UDispatchMissionDefinition>(const_cast<UDispatchMissionDefinition*>(Def)));
	}

	// The team is back: haul to the stores, agents home.
	for (const FDispatchHaulEntry& Haul : Report.Haul)
	{
		if (Haul.IsResource())
		{
			AddToStockpile(Haul.Resource, Haul.Amount);
		}
		if (Haul.IsItem())
		{
			AddItemToStockpile(Haul.Item, Haul.Count, Haul.Condition01);
		}
	}

	for (const FName& Id : Returning)
	{
		FDispatchAgentState* Agent = FindAgent(Id);
		if (!Agent)
		{
			continue;
		}
		Agent->CurrentMissionId.Invalidate();
		Agent->Status = Agent->Health01 < Settings->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available;
		if (bSuccess)
		{
			++Agent->MissionsSucceeded;
		}
		else
		{
			++Agent->MissionsFailed;
		}
		GrantExperience(*Agent, Def, Outcome);
	}

	Reports.Add(Report);
	while (Reports.Num() > Settings->MaxReports)
	{
		Reports.RemoveAt(0);
	}

	FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + 3);
	if (Returning.Num() > 0)
	{
		const TArray<FDispatchRadioLine>& Lines = GetRadioLines()->BackInShip;
		float Hauled = 0.f;
		for (const FDispatchHaulEntry& Haul : Report.Haul)
		{
			Hauled += Haul.Amount;
		}
		SayLine(MissionId, Returning[0], Lines, Rng, DispatchTags::Log_Report, Hauled);
	}

	if (FDispatchActiveMission* Now = FindMissionMutable(MissionId))
	{
		SetMissionState(*Now, bSuccess ? EDispatchMissionState::Completed : EDispatchMissionState::Failed);
	}
	for (const FName& Id : Returning)
	{
		NotifyAgentChanged(Id);
		PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Returned, Id, Zone);
	}
	OnMissionFinished.Broadcast(Report);
	PublishGameplayEvent(bSuccess ? DispatchTags::Event_Dispatch_Mission_Completed : DispatchTags::Event_Dispatch_Mission_Failed,
		Returning.Num() > 0 ? Returning[0] : NAME_None, Zone, Report.Target.Resource);
	CheckLowSupplies();

	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s finished: %s, %d/%d back."),
		*MissionId.ToString(), *UEnum::GetValueAsString(Outcome), Returning.Num(), Report.AgentIds.Num());
}

bool UDispatchSubsystem::RecallMission(const FGuid& MissionId)
{
	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || M->state == EDispatchMissionState::Returning)
	{
		return false;
	}
	TurnBack(MissionId, /*bByRecall*/ true);
	return true;
}

#undef LOCTEXT_NAMESPACE
