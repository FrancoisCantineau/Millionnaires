#include "DispatchShipWorldBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "Map/Events/IncidentDefinition.h"
#include "Text/GameTextSettings.h"

#include "GameplayTagsManager.h"

#include "Engine/GameInstance.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "DispatchShipWorldBridge"

namespace DispatchShipWorldBridgePrivate
{
	/** Seconds between two checks of the repairs to offer again. */
	constexpr float RefreshInterval = 5.f;

	bool IsOut(EDispatchMissionState State)
	{
		return State == EDispatchMissionState::Accepted || State == EDispatchMissionState::Traveling
			|| State == EDispatchMissionState::Working || State == EDispatchMissionState::Returning;
	}
}

void UDispatchShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UIncidentManager* Incidents = Collection.InitializeDependency<UIncidentManager>();
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);

	if (Incidents)
	{
		BoundIncidents = Incidents;
		Incidents->OnIncidentTriggered.AddDynamic(this, &UDispatchShipWorldBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.AddDynamic(this, &UDispatchShipWorldBridge::HandleIncidentResolved);
		Incidents->OnIncidentsRestored.AddDynamic(this, &UDispatchShipWorldBridge::HandleIncidentsRestored);
	}
	if (Dispatch)
	{
		BoundDispatch = Dispatch;
		Dispatch->OnMissionFinished.AddDynamic(this, &UDispatchShipWorldBridge::HandleMissionFinished);
		Dispatch->OnRestored.AddDynamic(this, &UDispatchShipWorldBridge::HandleDispatchRestored);
	}
	if (Incidents && Dispatch && GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().SetTimer(RefreshTimer, this, &UDispatchShipWorldBridge::RefreshRepairOffers,
			DispatchShipWorldBridgePrivate::RefreshInterval, /*bLoop*/ true);
	}
}

void UDispatchShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* Incidents = BoundIncidents.Get())
	{
		Incidents->OnIncidentTriggered.RemoveDynamic(this, &UDispatchShipWorldBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.RemoveDynamic(this, &UDispatchShipWorldBridge::HandleIncidentResolved);
		Incidents->OnIncidentsRestored.RemoveDynamic(this, &UDispatchShipWorldBridge::HandleIncidentsRestored);
	}
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnMissionFinished.RemoveDynamic(this, &UDispatchShipWorldBridge::HandleMissionFinished);
		Dispatch->OnRestored.RemoveDynamic(this, &UDispatchShipWorldBridge::HandleDispatchRestored);
	}
	if (GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().ClearTimer(RefreshTimer);
	}
	BoundIncidents.Reset();
	BoundDispatch.Reset();
	HitStages.Reset();
	NextOfferTime.Reset();
	NothingToFix.Reset();
	Super::Deinitialize();
}

int32 UDispatchShipWorldBridge::SeverityWeight(EShipIncidentSeverity Severity)
{
	return static_cast<int32>(Severity) + 1;
}

FText UDispatchShipWorldBridge::IncidentName(const FShipIncident& Incident)
{
	if (Incident.Definition && !Incident.Definition->Title.IsEmpty())
	{
		return Incident.Definition->Title;
	}
	FString Name = Incident.IncidentTag.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}

bool UDispatchShipWorldBridge::ZonesOverlap(const FShipIncident& Incident, const FGameplayTag& MissionZone)
{
	if (!Incident.AffectedZone.IsValid())
	{
		return true; // the whole ship
	}
	if (!MissionZone.IsValid())
	{
		return false;
	}
	// The team is inside the incident's zone, or the incident is somewhere in the team's zone.
	return MissionZone.MatchesTag(Incident.AffectedZone) || Incident.AffectedZone.MatchesTag(MissionZone);
}

const FDispatchRepairRule* UDispatchShipWorldBridge::FindRule(const FGameplayTag& IncidentTag) const
{
	const FDispatchRepairRule* Best = nullptr;
	int32 BestDepth = -1;
	for (const FDispatchRepairRule& Rule : RepairRules)
	{
		if (Rule.IncidentTag.IsValid() && !Rule.Mission.IsNull() && IncidentTag.MatchesTag(Rule.IncidentTag))
		{
			const int32 Depth = UGameplayTagsManager::Get().GetNumberOfTagNodes(Rule.IncidentTag);
			if (Depth > BestDepth)
			{
				Best = &Rule;
				BestDepth = Depth;
			}
		}
	}
	return Best;
}

bool UDispatchShipWorldBridge::IsAlreadyHandled(const UDispatchSubsystem& Dispatch, const UDispatchMissionDefinition* Definition, const FGameplayTag& Zone)
{
	for (const FDispatchMissionOffer& Offer : Dispatch.GetOffers())
	{
		if (Offer.definition == Definition && Offer.target.Zone == Zone)
		{
			return true;
		}
	}
	for (const FDispatchActiveMission& Mission : Dispatch.GetActiveMissions())
	{
		if (Mission.definition == Definition && Mission.target.Zone == Zone && !Mission.IsFinished())
		{
			return true;
		}
	}
	return false;
}

void UDispatchShipWorldBridge::HandleIncidentTriggered(FShipIncident Incident)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Dispatch || Incident.bIsResolved)
	{
		return;
	}
	if (const UIncidentManager* Incidents = BoundIncidents.Get(); Incidents && Incidents->IsRestoring())
	{
		return; // a save coming back: the teams already took that hit (see HandleIncidentsRestored)
	}

	// The manager fires Triggered again after each escalation: only the first one is "new".
	const bool bNew = !HitStages.Contains(Incident.IncidentID);
	if (bNew && bLogIncidents)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Incident"), IncidentName(Incident));
		Args.Add(TEXT("Zone"), UIncidentManager::GetZoneDisplayName(Incident.AffectedZone));
		const FText Line = FText::Format(GameText::Get(TEXT("DispatchShipWorld.Log.Incident"),
			LOCTEXT("Log.Incident", "Dashboard: {Incident} - {Zone}.")), Args);
		Dispatch->AddLog(FGuid(), NAME_None, Line, DispatchTags::Log_System);
	}
	HitTeamsOut(*Dispatch, Incident);
	TryOfferRepair(*Dispatch, Incident);
}

void UDispatchShipWorldBridge::HitTeamsOut(UDispatchSubsystem& Dispatch, const FShipIncident& Incident)
{
	const int32* AppliedStage = HitStages.Find(Incident.IncidentID);
	if (AppliedStage && *AppliedStage >= Incident.EscalationStage)
	{
		return;
	}
	HitStages.Add(Incident.IncidentID, Incident.EscalationStage);

	const float Weight = static_cast<float>(SeverityWeight(Incident.Severity));
	TArray<FText> Lines = GameText::GetAll(TEXT("DispatchShipWorld.Radio.Incident."));
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Radio.Default", "{Agent} here... {Incident}, right where we are. We keep going."));
	}

	for (const FDispatchActiveMission& Mission : Dispatch.GetActiveMissions())
	{
		if (!DispatchShipWorldBridgePrivate::IsOut(Mission.state) || !ZonesOverlap(Incident, Mission.target.Zone))
		{
			continue;
		}
		Dispatch.AddMissionSuccessModifier(Mission.missionId, -SuccessPenaltyPerSeverity * Weight);
		for (const FName& AgentId : Mission.activeAgentIds)
		{
			Dispatch.AddAgentStress(AgentId, StressPerSeverity * Weight);
		}
		const FName Speaker = Mission.activeAgentIds.Num() > 0 ? Mission.activeAgentIds[FMath::RandHelper(Mission.activeAgentIds.Num())] : NAME_None;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Agent"), Speaker.IsNone() ? FText::GetEmpty() : Dispatch.GetAgentDisplayName(Speaker));
		Args.Add(TEXT("Incident"), IncidentName(Incident));
		Args.Add(TEXT("Zone"), Mission.target.ZoneName);
		Dispatch.AddLog(Mission.missionId, Speaker, FText::Format(Lines[FMath::RandHelper(Lines.Num())], Args), DispatchTags::Log_Radio);
	}
}

void UDispatchShipWorldBridge::TryOfferRepair(UDispatchSubsystem& Dispatch, const FShipIncident& Incident)
{
	if (Incident.bIsResolved || !Incident.AffectedZone.IsValid())
	{
		return;
	}
	const FDispatchRepairRule* Rule = FindRule(Incident.IncidentTag);
	if (!Rule || Incident.Severity < Rule->MinSeverity)
	{
		return; // an escalation may bring it up to the rule later
	}
	UDispatchMissionDefinition* Definition = Rule->Mission.LoadSynchronous();
	if (!Definition)
	{
		return;
	}
	if (IsAlreadyHandled(Dispatch, Definition, Incident.AffectedZone))
	{
		// One repair covers every incident of that kind in the zone. The wait starts when it ends.
		NextOfferTime.Add(Incident.IncidentID, Dispatch.GetElapsedSeconds() + RepairRetrySeconds);
		return;
	}
	const double* WaitUntil = NextOfferTime.Find(Incident.IncidentID);
	if (WaitUntil && Dispatch.GetElapsedSeconds() < *WaitUntil)
	{
		return;
	}
	MakeRoomForRepair(Dispatch, Incident.AffectedZone);
	// Refused (the zone already has a team or an offer worth keeping): the next check tries again.
	if (Dispatch.CreateOfferInZone(Definition, Incident.AffectedZone).IsValid())
	{
		NextOfferTime.Add(Incident.IncidentID, Dispatch.GetElapsedSeconds() + RepairRetrySeconds);
	}
}

void UDispatchShipWorldBridge::MakeRoomForRepair(UDispatchSubsystem& Dispatch, const FGameplayTag& Zone)
{
	for (const FDispatchActiveMission& Team : Dispatch.GetActiveMissions())
	{
		if (Team.target.Zone == Zone && !Team.IsFinished())
		{
			return; // no repair before they are back, whatever is on the board
		}
	}
	for (const FDispatchMissionOffer& Offer : Dispatch.GetOffers())
	{
		if (Offer.target.Zone == Zone && Offer.definition && !Offer.definition->bScriptOnly && !Offer.bRequestedByPlayer)
		{
			Dispatch.DeclineOffer(Offer.offerId);
		}
	}
}

void UDispatchShipWorldBridge::RefreshRepairOffers()
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UIncidentManager* Incidents = BoundIncidents.Get();
	if (!Dispatch || !Incidents || RepairRules.Num() == 0 || Dispatch->IsPaused())
	{
		return;
	}
	for (const FShipIncident& Incident : Incidents->GetActiveIncidents())
	{
		TryOfferRepair(*Dispatch, Incident);
	}
	SendTeamsHome(*Dispatch, *Incidents);
}

void UDispatchShipWorldBridge::SendTeamsHome(UDispatchSubsystem& Dispatch, const UIncidentManager& Incidents)
{
	for (auto It = NothingToFix.CreateIterator(); It; ++It)
	{
		FDispatchActiveMission Team;
		if (!Dispatch.TryGetActiveMission(*It, Team) || Team.IsFinished())
		{
			It.RemoveCurrent();
			continue;
		}
		if (Team.outcome != EDispatchMissionOutcome::None)
		{
			continue; // on the way back already
		}
		const FDispatchRepairRule* Rule = RepairRules.FindByPredicate([&Team](const FDispatchRepairRule& R)
		{
			return !R.Mission.IsNull() && R.Mission.Get() == Team.definition;
		});
		if (!Rule || HasIncident(Incidents, *Rule, Team.target.Zone))
		{
			It.RemoveCurrent(); // it broke again meanwhile: the team is not going there for nothing
			continue;
		}
		if (Dispatch.FinishWorkEarly(*It))
		{
			const FName Speaker = Team.activeAgentIds.Num() > 0 ? Team.activeAgentIds[0] : NAME_None;
			FFormatNamedArguments Args;
			Args.Add(TEXT("Agent"), Dispatch.GetAgentDisplayName(Speaker));
			Args.Add(TEXT("Zone"), Team.target.ZoneName);
			Dispatch.AddLog(*It, Speaker, FText::Format(GameText::Get(TEXT("DispatchShipWorld.Radio.NothingToFix"),
				LOCTEXT("Radio.NothingToFix", "{Agent}: Nothing left to repair in {Zone}. We're heading back.")), Args), DispatchTags::Log_Report);
		}
	}
}

bool UDispatchShipWorldBridge::HasIncident(const UIncidentManager& Incidents, const FDispatchRepairRule& Rule, const FGameplayTag& Zone, const FGuid& Except)
{
	return Incidents.GetActiveIncidentsInZone(Zone).ContainsByPredicate([&Rule, &Except](const FShipIncident& Incident)
	{
		return Incident.IncidentID != Except && !Incident.bIsResolved && Incident.IncidentTag.MatchesTag(Rule.IncidentTag);
	});
}

void UDispatchShipWorldBridge::HandleDispatchRestored()
{
	NothingToFix.Reset();
	NextOfferTime.Reset();
}

void UDispatchShipWorldBridge::HandleIncidentResolved(FShipIncident Incident)
{
	HitStages.Remove(Incident.IncidentID);
	NextOfferTime.Remove(Incident.IncidentID);

	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UIncidentManager* Incidents = BoundIncidents.Get();
	if (Incidents && Incidents->IsRestoring())
	{
		return; // offers come from the same save: keep them
	}
	const FDispatchRepairRule* Rule = FindRule(Incident.IncidentTag);
	if (!bWithdrawStaleOffers || !Dispatch || !Incidents || !Rule || !Incident.AffectedZone.IsValid())
	{
		return;
	}
	// Still something of that kind to repair there? Keep the offer.
	if (HasIncident(*Incidents, *Rule, Incident.AffectedZone, Incident.IncidentID))
	{
		return;
	}
	const UDispatchMissionDefinition* Definition = Rule->Mission.Get();
	for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
	{
		if (Definition && Offer.definition == Definition && Offer.target.Zone == Incident.AffectedZone)
		{
			Dispatch->DeclineOffer(Offer.offerId);
		}
	}
	// Someone else fixed it: the teams hear about it at the next check, unless the player's own mission tells them first
	// (DispatchMissionBridge). A team that did the work itself is finished by now.
	for (const FDispatchActiveMission& Team : Dispatch->GetActiveMissions())
	{
		if (Definition && Team.definition == Definition && Team.target.Zone == Incident.AffectedZone && !Team.IsFinished())
		{
			NothingToFix.Add(Team.missionId);
		}
	}
}

void UDispatchShipWorldBridge::HandleIncidentsRestored()
{
	HitStages.Reset();
	NextOfferTime.Reset();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UIncidentManager* Incidents = BoundIncidents.Get();
	if (!Dispatch || !Incidents)
	{
		return;
	}
	for (const FShipIncident& Incident : Incidents->GetActiveIncidents())
	{
		// Already weighed on the teams before the save: only the repair offer comes back.
		HitStages.Add(Incident.IncidentID, Incident.EscalationStage);
		TryOfferRepair(*Dispatch, Incident);
	}
}

void UDispatchShipWorldBridge::HandleMissionFinished(const FDispatchMissionReport& Report)
{
	UIncidentManager* Incidents = BoundIncidents.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	// It was fixed without them: what broke there since then is not repaired by their walk back.
	const bool bForNothing = NothingToFix.Remove(Report.MissionId) > 0;
	if (!Incidents || bForNothing || Report.Outcome != EDispatchMissionOutcome::Success || !Report.Target.Zone.IsValid())
	{
		return;
	}
	for (const FDispatchRepairRule& Rule : RepairRules)
	{
		if (Rule.Mission.IsNull() || Rule.Mission.ToSoftObjectPath() != Report.Definition.ToSoftObjectPath())
		{
			continue;
		}
		const int32 Count = Incidents->ResolveIncidentsMatching(Rule.IncidentTag, Report.Target.Zone, /*bIncludeSubZones*/ true);
		if (Count > 0 && Dispatch)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Incident"), FText::FromString(Rule.IncidentTag.ToString()));
			Args.Add(TEXT("Zone"), Report.Target.ZoneName);
			Dispatch->AddLog(Report.MissionId, NAME_None, FText::Format(GameText::Get(TEXT("DispatchShipWorld.Log.Repaired"),
				LOCTEXT("Log.Repaired", "Repair done in {Zone}.")), Args), DispatchTags::Log_System);
		}
	}
}

#undef LOCTEXT_NAMESPACE
