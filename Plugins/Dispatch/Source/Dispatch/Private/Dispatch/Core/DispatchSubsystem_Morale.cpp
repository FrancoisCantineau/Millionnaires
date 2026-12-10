// UDispatchSubsystem: Morale (rest, panic, flight, crew-wide stress from bus events).
#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchSubsystemPrivate.h"

#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchTags.h"
#include "DispatchModule.h"
#include "Engine/GameInstance.h"
#include "Event/GameplayEventBus.h"

// =============================================================================================
// Rest

bool UDispatchSubsystem::RestAgent(FName AgentId, float Hours)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsInShip() || Agent->Status == EDispatchAgentStatus::Resting)
	{
		return false;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const float Sleep = Hours > 0.f ? Hours : Settings->DefaultRestHours;
	Agent->RestUntilSeconds = ElapsedSeconds + Sleep / 24.f * FMath::Max(60.f, Settings->SecondsPerDay);
	SetAgentStatus(*Agent, EDispatchAgentStatus::Resting);

	FRandomStream Rng = MakeRng(GetTypeHash(AgentId) + 17);
	SayLine(FGuid(), AgentId, GetRadioLines()->Resting, Rng, DispatchTags::Log_Radio);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Resting, AgentId, FGameplayTag());
	return true;
}

bool UDispatchSubsystem::WakeAgent(FName AgentId)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || Agent->Status != EDispatchAgentStatus::Resting)
	{
		return false;
	}
	Agent->RestUntilSeconds = ElapsedSeconds;
	SetAgentStatus(*Agent, Agent->Health01 < GetDefault<UDispatchSettings>()->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available);
	return true;
}

void UDispatchSubsystem::AddCrewStress(float Amount01)
{
	if (FMath::IsNearlyZero(Amount01))
	{
		return;
	}
	TArray<FName> InShip;
	for (const FDispatchAgentState& Agent : Crew)
	{
		if (Agent.IsInShip())
		{
			InShip.Add(Agent.AgentId);
		}
	}
	for (const FName& Id : InShip)
	{
		AddAgentStress(Id, Amount01);
	}
}

// =============================================================================================
// Bus events that weigh on (or lift) everyone

void UDispatchSubsystem::ListenToMoraleEvents()
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	for (const TPair<FName, float>& Entry : GetDefault<UDispatchSettings>()->CrewStressOnEvents)
	{
		// Unknown tag = the plugin that sends it is disabled.
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Entry.Key, /*ErrorIfNotFound*/ false);
		if (!Tag.IsValid() || FMath::IsNearlyZero(Entry.Value))
		{
			continue;
		}
		TWeakObjectPtr<UDispatchSubsystem> WeakThis(this);
		const float Amount = Entry.Value;
		Bus->SubscribeNative(Tag, this, [WeakThis, Amount](const FEventContext&)
		{
			if (UDispatchSubsystem* Self = WeakThis.Get())
			{
				Self->AddCrewStress(Amount);
			}
		});
	}
}

// =============================================================================================
// Nerve

void UDispatchSubsystem::CheckTeamNerve(const FGuid& MissionId, bool bCanFlee)
{
	const FDispatchActiveMission* Mission = FindMissionMutable(MissionId);
	if (!Mission || Mission->IsFinished())
	{
		return;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const TArray<FName> Team = Mission->activeAgentIds;
	const FGameplayTag Zone = Mission->target.Zone;
	FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + (bCanFlee ? 101 : 211));

	for (const FName& AgentId : Team)
	{
		const FDispatchAgentState* Agent = FindAgent(AgentId);
		if (!Agent || !Agent->IsAlive() || Agent->Status == EDispatchAgentStatus::Missing || Agent->Stress01 < Settings->PanicStress01)
		{
			continue;
		}
		// From PanicChance at the threshold to twice that at full stress.
		const float Over = FMath::GetRangePct(Settings->PanicStress01, 1.f, Agent->Stress01);
		if (Rng.FRand() >= FMath::Clamp(Settings->PanicChance01 * (1.f + Over), 0.f, 1.f))
		{
			continue;
		}

		if (bCanFlee && Agent->Stress01 >= Settings->FleeStress01 && Rng.FRand() < Settings->FleeChance01)
		{
			// Runs off and hides in the zone: Missing, can be found (rescue, intercom call).
			UE_LOG(LogDispatch, Log, TEXT("[Dispatch] %s fled in %s."), *AgentId.ToString(), *Zone.ToString());
			bLosingByFlight = true;
			LoseAgent(AgentId, MissionId, /*bDead*/ false);
			bLosingByFlight = false;
			PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Fled, AgentId, Zone);
			if (!FindMissionMutable(MissionId) || FindMissionMutable(MissionId)->IsFinished())
			{
				return;
			}
			continue;
		}

		SayLine(MissionId, AgentId, GetRadioLines()->Panic, Rng, DispatchTags::Log_Alert);
		AddMissionSuccessModifier(MissionId, -Settings->PanicSuccessPenalty01);
		for (const FName& Other : Team)
		{
			if (Other != AgentId)
			{
				AddAgentStress(Other, Settings->PanicStressToTeam01);
			}
		}
		PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Panicked, AgentId, Zone);
	}
}
