// UDispatchSubsystem: What mission effects do (damage, loss, rewards, haul).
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
// Missions: what effects do

void UDispatchSubsystem::DamageAgent(FName AgentId, float Damage01, const FGuid& MissionId, FGameplayTag Condition, bool bCanTakeDown)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsAlive() || Damage01 <= 0.f)
	{
		return;
	}
	const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous();
	const float Reduction = FMath::Clamp((Profile ? Profile->Toughness01 : 0.f) + GetAgentGearTotals(AgentId).Protection01, 0.f, 0.9f);
	const float Damage = Damage01 * (1.f - Reduction) * (CrewService ? FMath::Max(0.f, CrewService->GetDamageMultiplier(AgentId)) : 1.f);

	Agent = FindAgent(AgentId);
	const float Before = Agent->Health01;
	Agent->Health01 = FMath::Max(bCanTakeDown ? 0.f : 0.05f, Before - Damage);
	if (Condition.IsValid())
	{
		Agent->Conditions.AddTag(Condition);
	}
	const float Lost = Before - Agent->Health01;
	const bool bDown = Agent->Health01 <= DispatchPrivate::Epsilon;

	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		FDispatchCasualty* Casualty = M->casualties.FindByPredicate([&](const FDispatchCasualty& C) { return C.AgentId == AgentId; });
		if (!Casualty)
		{
			Casualty = &M->casualties.AddDefaulted_GetRef();
			Casualty->AgentId = AgentId;
			Casualty->Status = EDispatchAgentStatus::OnMission;
		}
		Casualty->HealthLost01 += Lost;
	}

	// Pain is frightening.
	AddAgentStress(AgentId, Damage * 0.5f);

	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	FRandomStream Rng = MakeRng(GetTypeHash(AgentId) + FMath::RoundToInt(Damage * 1000.f));
	SayLine(MissionId, AgentId, GetRadioLines()->AgentInjured, Rng, DispatchTags::Log_Alert);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Injured, AgentId, M ? M->target.Zone : FGameplayTag());

	if (bDown && bCanTakeDown)
	{
		const bool bDead = Rng.FRand() >= GetDefault<UDispatchSettings>()->MissingInsteadOfDeathChance01;
		LoseAgent(AgentId, MissionId, bDead);
	}
	else
	{
		NotifyAgentChanged(AgentId);
	}
}

void UDispatchSubsystem::LoseAgent(FName AgentId, const FGuid& MissionId, bool bDead, FGameplayTag KnownZone)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsAlive() || Agent->Status == EDispatchAgentStatus::Missing)
	{
		return;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	FGameplayTag Zone = KnownZone;
	TArray<FName> Others;
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->activeAgentIds.Remove(AgentId);
		Others = M->activeAgentIds;
		Zone = M->target.Zone;
		FDispatchCasualty* Casualty = M->casualties.FindByPredicate([&](const FDispatchCasualty& C) { return C.AgentId == AgentId; });
		if (!Casualty)
		{
			Casualty = &M->casualties.AddDefaulted_GetRef();
			Casualty->AgentId = AgentId;
		}
		Casualty->Status = bDead ? EDispatchAgentStatus::Dead : EDispatchAgentStatus::Missing;
	}

	Agent = FindAgent(AgentId);
	const EDispatchAgentStatus NewStatus = bDead ? EDispatchAgentStatus::Dead : EDispatchAgentStatus::Missing;
	Agent->LastKnownZone = Zone;
	Agent->CurrentMissionId.Invalidate();
	if (bDead)
	{
		Agent->Health01 = 0.f;
		Agent->Loadout.Reset();
	}
	else
	{
		// Missing: alive somewhere, keeps what he carries (found again with it).
		Agent->Health01 = FMath::Max(Agent->Health01, 0.1f);
	}
	SetAgentStatus(*Agent, NewStatus);

	// Everyone feels it.
	TArray<FName> CrewIds;
	for (const FDispatchAgentState& Other : Crew)
	{
		if (Other.IsInCrew())
		{
			CrewIds.Add(Other.AgentId);
		}
	}
	for (const FName& Id : CrewIds)
	{
		AddAgentStress(Id, Settings->StressOnCrewLoss01);
	}

	FRandomStream Rng = MakeRng(GetTypeHash(AgentId) * 3);
	SayLine(MissionId, Others.Num() > 0 ? Others[0] : NAME_None, bLosingByFlight ? GetRadioLines()->Fled : GetRadioLines()->AgentLost, Rng, DispatchTags::Log_Alert, 0.f, AgentId);

	if (ZoneService)
	{
		ZoneService->OnAgentLost(AgentId, Zone, NewStatus);
	}
	PublishGameplayEvent(bDead ? DispatchTags::Event_Dispatch_Agent_Dead : DispatchTags::Event_Dispatch_Agent_Missing, AgentId, Zone);

	if (!bApplyingEffects)
	{
		CheckWipeout(MissionId);
	}
}

void UDispatchSubsystem::DelayMission(const FGuid& MissionId, float Seconds)
{
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->stageDuration = FMath::Max(0.1f, M->stageDuration + Seconds);
	}
}

void UDispatchSubsystem::AddMissionSuccessModifier(const FGuid& MissionId, float Delta01)
{
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->successModifier01 += Delta01;
	}
}

void UDispatchSubsystem::GrantReward(const FGuid& MissionId, const FDispatchRewardEntry& Reward, float Multiplier, FRandomStream& Rng)
{
	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || Multiplier <= 0.f)
	{
		return;
	}
	const FDispatchMissionTarget Target = M->target;

	if (Reward.Resource.IsValid())
	{
		float Amount = DispatchPrivate::RandIn(Rng, Reward.AmountRange.X, Reward.AmountRange.Y) * Multiplier;
		if (Reward.bTakeFromTargetZone && ZoneService)
		{
			Amount = ZoneService->CollectResource(Target, Reward.Resource, Amount);
		}
		if (Amount > 0.f)
		{
			FDispatchHaulEntry Haul;
			Haul.Resource = Reward.Resource;
			Haul.Amount = Amount;
			AddHaul(MissionId, Haul);
		}
	}
	if (!Reward.Item.IsNull())
	{
		const int32 Count = FMath::RoundToInt(Rng.RandRange(FMath::Min(Reward.CountRange.X, Reward.CountRange.Y), FMath::Max(Reward.CountRange.X, Reward.CountRange.Y)) * Multiplier);
		if (Count > 0)
		{
			FDispatchHaulEntry Haul;
			Haul.Item = Reward.Item;
			Haul.Count = Count;
			AddHaul(MissionId, Haul);
		}
	}
}

void UDispatchSubsystem::AddHaul(const FGuid& MissionId, const FDispatchHaulEntry& Entry)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || (!Entry.IsResource() && !Entry.IsItem()))
	{
		return;
	}
	if (Entry.IsResource())
	{
		if (FDispatchHaulEntry* Same = M->haul.FindByPredicate([&](const FDispatchHaulEntry& H) { return H.Resource == Entry.Resource && H.Item.IsNull(); }))
		{
			Same->Amount += Entry.Amount;
			return;
		}
	}
	else if (FDispatchHaulEntry* Same = M->haul.FindByPredicate([&](const FDispatchHaulEntry& H) { return H.Item == Entry.Item && FMath::IsNearlyEqual(H.Condition01, Entry.Condition01, 0.01f); }))
	{
		Same->Count += Entry.Count;
		return;
	}
	M->haul.Add(Entry);
}

void UDispatchSubsystem::TurnBack(const FGuid& MissionId, bool bByRecall)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || M->state == EDispatchMissionState::Returning)
	{
		return;
	}
	const bool bWasTraveling = M->state == EDispatchMissionState::Traveling || M->state == EDispatchMissionState::Accepted;
	const float Walked = M->stageTime;
	if (M->outcome == EDispatchMissionOutcome::None)
	{
		// Turned back before the work was done.
		M->outcome = EDispatchMissionOutcome::Failure;
	}
	M->bRecalled = bByRecall;
	const FName Speaker = M->activeAgentIds.Num() > 0 ? M->activeAgentIds[0] : NAME_None;

	SetMissionState(*M, EDispatchMissionState::Returning);
	if (bWasTraveling)
	{
		if (FDispatchActiveMission* Now = FindMissionMutable(MissionId))
		{
			// Half way there = half way back.
			Now->stageDuration = FMath::Max(3.f, Walked);
		}
	}
	if (bByRecall)
	{
		FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + 11);
		SayLine(MissionId, Speaker, GetRadioLines()->Recalled, Rng, DispatchTags::Log_Radio);
	}
}

#undef LOCTEXT_NAMESPACE
