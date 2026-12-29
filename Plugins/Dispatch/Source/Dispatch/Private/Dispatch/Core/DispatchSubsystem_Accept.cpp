// UDispatchSubsystem: Accepting missions.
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
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Dispatch"

// =============================================================================================
// Missions: accept

bool UDispatchSubsystem::CanAcceptOffer(const FGuid& OfferId, const TArray<FName>& AgentIds, FText& OutReason) const
{
	FDispatchMissionOffer Offer;
	if (!TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		OutReason = GameText::Get(TEXT("Dispatch.Why.OfferGone"), LOCTEXT("OfferGone", "This mission is no longer offered."));
		return false;
	}

	const FDispatchMissionSuccessModel& Model = Offer.definition->successModel;
	const int32 MinAgents = Offer.missionMode == EDispatchMissionMode::FPS ? 1 : FMath::Max(1, Model.minAgents);
	const int32 MaxAgents = Offer.missionMode == EDispatchMissionMode::FPS ? 1 : FMath::Max(MinAgents, Model.maxAgents);
	if (AgentIds.Num() < MinAgents || AgentIds.Num() > MaxAgents)
	{
		OutReason = FText::Format(GameText::Get(TEXT("Dispatch.Why.TeamSize"), LOCTEXT("TeamSize", "Needs {0} to {1} crew members.")), FText::AsNumber(MinAgents), FText::AsNumber(MaxAgents));
		return false;
	}

	TSet<FName> Seen;
	for (const FName& Id : AgentIds)
	{
		if (Seen.Contains(Id))
		{
			OutReason = GameText::Get(TEXT("Dispatch.Why.Duplicate"), LOCTEXT("Duplicate", "The same crew member is picked twice."));
			return false;
		}
		Seen.Add(Id);

		FText AgentReason;
		if (!CanAgentGo(Id, AgentReason))
		{
			OutReason = FText::Format(LOCTEXT("AgentCannot", "{0}: {1}"), GetAgentDisplayName(Id), AgentReason);
			return false;
		}
	}
	OutReason = FText::GetEmpty();
	return true;
}

FGuid UDispatchSubsystem::AcceptOffer(const FGuid& OfferId, const TArray<FName>& AgentIds)
{
	FText Reason;
	if (!CanAcceptOffer(OfferId, AgentIds, Reason))
	{
		UE_LOG(LogDispatch, Warning, TEXT("[Dispatch] Offer %s refused: %s"), *OfferId.ToString(), *Reason.ToString());
		// Saying no on the radio is part of the fiction.
		for (const FName& Id : AgentIds)
		{
			const FDispatchAgentState* Agent = FindAgent(Id);
			if (Agent && Agent->Status == EDispatchAgentStatus::Available && Agent->Stress01 >= GetDefault<UDispatchSettings>()->RefuseMissionStress01)
			{
				FRandomStream Rng = MakeRng(GetTypeHash(Id));
				SayLine(FGuid(), Id, GetRadioLines()->Refusal, Rng, DispatchTags::Log_Radio);
				break;
			}
		}
		return FGuid();
	}

	FDispatchMissionOffer Offer;
	TryGetOffer(OfferId, Offer);
	Offers.RemoveAll([&](const FDispatchMissionOffer& O) { return O.offerId == OfferId; });

	FDispatchActiveMission Mission;
	Mission.missionId = FGuid::NewGuid();
	Mission.sourceOfferId = Offer.offerId;
	Mission.definition = Offer.definition;
	Mission.missionMode = Offer.missionMode;
	Mission.missionLocation = Offer.missionLocation;
	Mission.locationActor = Offer.locationActor;
	Mission.worldLocation = Offer.worldLocation;
	Mission.difficulty = Offer.difficulty;
	Mission.seed = Offer.seed;
	Mission.target = Offer.target;
	Mission.agentIds = AgentIds;
	Mission.activeAgentIds = AgentIds;
	Mission.startTime = ElapsedSeconds;

	FDispatchMissionSuccessBreakdown Breakdown;
	Mission.successChance01 = ComputeSuccessChance(Offer.definition, Offer.difficulty, Offer.target, AgentIds, Breakdown);

	const UDispatchMissionDefinition* Def = Offer.definition;
	for (const FName& Id : AgentIds)
	{
		FDispatchAgentState* Agent = FindAgent(Id);
		if (!Agent)
		{
			continue;
		}
		Agent->CurrentMissionId = Mission.missionId;
		Agent->Status = EDispatchAgentStatus::OnMission;
		Agent->Fatigue01 = FMath::Clamp(Agent->Fatigue01 + Def->fatiguePerMission01, 0.f, 1.f);
		if (const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous())
		{
			Mission.assignedProfiles.AddUnique(const_cast<UDispatchAgentProfile*>(Profile));
		}
		if (APawn* Pawn = GetAgentPawn(Id))
		{
			Mission.assignedAgents.Add(Pawn);
		}
	}

	const FGuid MissionId = Mission.missionId;
	Missions.Add(MoveTemp(Mission));

	// Going out is stressful in itself and wears the gear.
	FRandomStream Rng = MakeRng(GetTypeHash(MissionId));
	for (const FName& Id : AgentIds)
	{
		AddAgentStress(Id, Def->stressPerMission01);
		FDispatchAgentState* Agent = FindAgent(Id);
		if (!Agent)
		{
			continue;
		}
		for (FDispatchLoadoutEntry& Entry : Agent->Loadout)
		{
			FDispatchGearStats Stats;
			if (Entry.IsUsable() && GetGearStats(Entry.Item, Stats))
			{
				// Never broken by just leaving: a piece at its last use still goes out once more.
				Entry.Condition01 = FMath::Max(0.01f, Entry.Condition01 - Stats.WearPerMission01);
			}
		}
		NotifyAgentChanged(Id);
	}

	OnOfferAccepted.Broadcast(OfferId, MissionId);
	OnOfferRemoved.Broadcast(OfferId);

	if (FDispatchActiveMission* Added = FindMissionMutable(MissionId))
	{
		SetMissionState(*Added, EDispatchMissionState::Accepted);
	}
	SayLine(MissionId, AgentIds.Num() > 0 ? AgentIds[0] : NAME_None, GetRadioLines()->Departure, Rng, DispatchTags::Log_Radio);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Mission_Accepted, AgentIds.Num() > 0 ? AgentIds[0] : NAME_None, Offer.target.Zone, Offer.target.Resource);

	if (FDispatchActiveMission* Added = FindMissionMutable(MissionId))
	{
		SetMissionState(*Added, EDispatchMissionState::Traveling);
	}
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s accepted: %d agent(s) to %s, chance %.0f%%"),
		*MissionId.ToString(), AgentIds.Num(), *Offer.target.Zone.ToString(), Breakdown.finalChance01 * 100.f);
	return MissionId;
}

FDispatchActiveMission* UDispatchSubsystem::FindMissionMutable(const FGuid& MissionId)
{
	return MissionId.IsValid() ? Missions.FindByPredicate([&](const FDispatchActiveMission& M) { return M.missionId == MissionId; }) : nullptr;
}

bool UDispatchSubsystem::TryGetActiveMission(const FGuid& MissionId, FDispatchActiveMission& OutMission) const
{
	if (const FDispatchActiveMission* Found = Missions.FindByPredicate([&](const FDispatchActiveMission& M) { return M.missionId == MissionId; }))
	{
		OutMission = *Found;
		return true;
	}
	return false;
}

bool UDispatchSubsystem::TryGetActiveMissionFromOffer(const FGuid& SourceOfferId, FDispatchActiveMission& OutMission) const
{
	if (const FDispatchActiveMission* Found = Missions.FindByPredicate([&](const FDispatchActiveMission& M) { return M.sourceOfferId == SourceOfferId; }))
	{
		OutMission = *Found;
		return true;
	}
	return false;
}

bool UDispatchSubsystem::IsAgentBusy(FName AgentId) const
{
	const FDispatchAgentState* Agent = FindAgent(AgentId);
	return Agent && Agent->Status == EDispatchAgentStatus::OnMission;
}

#undef LOCTEXT_NAMESPACE
