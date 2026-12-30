#include "Dispatch/Missions/DispatchMissionEvent.h"

#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "DispatchModule.h"

// ---------------------------------------------------------------------------------------------
// Context

float FDispatchEffectContext::RandRange(float Min, float Max) const
{
	const float Lo = FMath::Min(Min, Max);
	const float Hi = FMath::Max(Min, Max);
	if (FMath::IsNearlyEqual(Lo, Hi))
	{
		return Lo;
	}
	return Rng ? Rng->FRandRange(Lo, Hi) : FMath::FRandRange(Lo, Hi);
}

float FDispatchEffectContext::FRand() const
{
	return Rng ? Rng->FRand() : FMath::FRand();
}

// ---------------------------------------------------------------------------------------------
// Event

bool UDispatchMissionEvent::CanHappen(const FDispatchEventChanceInputs& Inputs) const
{
	if (!Inputs.Mission)
	{
		return false;
	}
	if (Inputs.Mission->activeAgentIds.Num() < MinTeamSize)
	{
		return false;
	}
	const FGameplayTagContainer& ZoneTraits = Inputs.Mission->target.ZoneTraits;
	if (RequiredZoneTraits.Num() > 0 && !ZoneTraits.HasAll(RequiredZoneTraits))
	{
		return false;
	}
	if (BlockedByZoneTraits.Num() > 0 && ZoneTraits.HasAny(BlockedByZoneTraits))
	{
		return false;
	}
	if (RequiredAgentTraits.Num() > 0 && !Inputs.TeamTraits.HasAny(RequiredAgentTraits))
	{
		return false;
	}
	return true;
}

float UDispatchMissionEvent::ComputeChance(const FDispatchEventChanceInputs& Inputs) const
{
	if (!Inputs.Mission)
	{
		return 0.f;
	}

	float Chance = BaseChance01;

	if (bScalesWithDifficulty)
	{
		const FDispatchMissionDifficulty& D = Inputs.Mission->difficulty;
		int32 Value10 = 0;
		switch (DifficultyMetric)
		{
		case EDispatchMissionDifficultyMetric::MonsterChance: Value10 = D.monsterChance10; break;
		case EDispatchMissionDifficultyMetric::LootChance: Value10 = D.lootChance10; break;
		case EDispatchMissionDifficultyMetric::ComplicationChance: Value10 = D.complicationChance10; break;
		default: break;
		}
		Chance += Value10 * ChancePerDifficultyPoint;
	}

	Chance += Inputs.ZoneDanger01 * ChancePerZoneDanger;

	if (bMitigatedBySkill && Inputs.BestTeamSkill10)
	{
		Chance -= Inputs.BestTeamSkill10(MitigatingSkill) * ChanceReductionPerSkillPoint;
	}

	if (bIsCombatEncounter)
	{
		Chance -= Inputs.TeamCombatPower01 * CombatChanceReduction;
	}

	return FMath::Clamp(Chance, 0.f, 1.f);
}

// ---------------------------------------------------------------------------------------------
// Effects

void UDispatchEffect_Damage::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch)
	{
		return;
	}
	for (const FName& AgentId : Context.TargetAgents)
	{
		const float Damage = Context.RandRange(DamageRange.X, DamageRange.Y);
		const FGameplayTag ToAdd = (Condition.IsValid() && Context.FRand() < ConditionChance01) ? Condition : FGameplayTag();
		Context.Dispatch->DamageAgent(AgentId, Damage, Context.MissionId, ToAdd, bCanTakeDown);
	}
}

void UDispatchEffect_Stress::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch)
	{
		return;
	}
	for (const FName& AgentId : Context.TargetAgents)
	{
		Context.Dispatch->AddAgentStress(AgentId, Context.RandRange(StressRange.X, StressRange.Y));
	}
}

void UDispatchEffect_Delay::Apply(FDispatchEffectContext& Context) const
{
	if (Context.Dispatch)
	{
		Context.Dispatch->DelayMission(Context.MissionId, Context.RandRange(SecondsRange.X, SecondsRange.Y));
	}
}

void UDispatchEffect_SuccessModifier::Apply(FDispatchEffectContext& Context) const
{
	if (Context.Dispatch)
	{
		Context.Dispatch->AddMissionSuccessModifier(Context.MissionId, Delta01);
	}
}

void UDispatchEffect_Find::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch || !Context.Rng)
	{
		return;
	}
	if (!bRandomFromZone)
	{
		Context.Dispatch->GrantReward(Context.MissionId, Reward, 1.f, *Context.Rng);
		return;
	}

	const FDispatchActiveMission* Mission = Context.Dispatch->FindMissionMutable(Context.MissionId);
	UDispatchZoneService* Zones = Context.Dispatch->GetZoneService();
	if (!Mission || !Zones)
	{
		return;
	}
	FDispatchHaulEntry Haul;
	const float Amount = Context.RandRange(Reward.AmountRange.X, Reward.AmountRange.Y);
	if (Zones->CollectBonusFind(Mission->target, Context.Rng->RandHelper(MAX_int32), Amount, Haul))
	{
		Context.Dispatch->AddHaul(Context.MissionId, Haul);
	}
}

void UDispatchEffect_WearGear::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch || !Context.Rng)
	{
		return;
	}
	for (const FName& AgentId : Context.TargetAgents)
	{
		Context.Dispatch->WearAgentGear(AgentId, bUseGearEncounterWear ? -1.f : Wear01, bWeaponsOnly, *Context.Rng);
	}
}

void UDispatchEffect_TurnBack::Apply(FDispatchEffectContext& Context) const
{
	if (Context.Dispatch)
	{
		Context.Dispatch->TurnBack(Context.MissionId, /*bByRecall*/ false);
	}
}

void UDispatchEffect_LoseAgent::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch)
	{
		return;
	}
	for (const FName& AgentId : Context.TargetAgents)
	{
		if (Context.FRand() < Chance01)
		{
			Context.Dispatch->LoseAgent(AgentId, Context.MissionId, bDead);
		}
	}
}

void UDispatchEffect_ZoneDanger::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch)
	{
		return;
	}
	const FDispatchActiveMission* Mission = Context.Dispatch->FindMissionMutable(Context.MissionId);
	UDispatchZoneService* Zones = Context.Dispatch->GetZoneService();
	if (Mission && Zones && Mission->target.Zone.IsValid())
	{
		Zones->ReportZoneDanger(Mission->target.Zone, Source, Delta01);
	}
}

void UDispatchEffect_DiscoverZone::Apply(FDispatchEffectContext& Context) const
{
	if (Context.Dispatch && Context.Dispatch->GetZoneService() && Zone.IsValid())
	{
		Context.Dispatch->GetZoneService()->DiscoverZone(Zone);
	}
}

void UDispatchEffect_RecruitSurvivor::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch || !Context.Rng)
	{
		return;
	}

	TArray<FName> Missing;
	if (bFindsMissingAgents)
	{
		const FDispatchActiveMission* Mission = Context.Dispatch->FindMissionMutable(Context.MissionId);
		const FGameplayTag Zone = Mission ? Mission->target.Zone : FGameplayTag();
		for (const FDispatchAgentState& State : Context.Dispatch->GetMissingAgents())
		{
			if (Zone.IsValid() && State.LastKnownZone.IsValid() && (Zone.MatchesTag(State.LastKnownZone) || State.LastKnownZone.MatchesTag(Zone)))
			{
				Context.Dispatch->ReturnMissingAgent(State.AgentId, FoundHealth01);
				return;
			}
			Missing.Add(State.AgentId);
		}
	}

	TArray<UDispatchAgentProfile*> Pool;
	for (const TSoftObjectPtr<UDispatchAgentProfile>& Soft : Candidates)
	{
		UDispatchAgentProfile* Profile = Soft.LoadSynchronous();
		if (!Profile)
		{
			continue;
		}
		FDispatchAgentState State;
		const bool bKnown = Context.Dispatch->GetAgentState(Profile->GetAgentIdOrName(), State);
		if (!bKnown || State.Status == EDispatchAgentStatus::NotRecruited)
		{
			Pool.Add(Profile);
		}
	}
	if (Candidates.Num() == 0)
	{
		for (const FDispatchAgentState& State : Context.Dispatch->GetCrew())
		{
			if (State.Status == EDispatchAgentStatus::NotRecruited)
			{
				if (UDispatchAgentProfile* Profile = State.Profile.LoadSynchronous())
				{
					Pool.Add(Profile);
				}
			}
		}
	}
	if (Pool.Num() == 0)
	{
		if (Missing.Num() > 0)
		{
			Context.Dispatch->ReturnMissingAgent(Missing[Context.Rng->RandRange(0, Missing.Num() - 1)], FoundHealth01);
		}
		return;
	}
	Context.Dispatch->RecruitAgent(Pool[Context.Rng->RandRange(0, Pool.Num() - 1)]);
}

void UDispatchEffect_PublishEvent::Apply(FDispatchEffectContext& Context) const
{
	if (!Context.Dispatch || !EventTag.IsValid())
	{
		return;
	}
	const FDispatchActiveMission* Mission = Context.Dispatch->FindMissionMutable(Context.MissionId);
	const FName Agent = Context.TargetAgents.Num() > 0 ? Context.TargetAgents[0] : NAME_None;
	Context.Dispatch->PublishGameplayEvent(EventTag, Agent, Mission ? Mission->target.Zone : FGameplayTag());
}

void UDispatchEffect_Blueprint::Apply(FDispatchEffectContext& Context) const
{
	OnApply(Context.Dispatch, Context.MissionId, Context.TargetAgents);
}
