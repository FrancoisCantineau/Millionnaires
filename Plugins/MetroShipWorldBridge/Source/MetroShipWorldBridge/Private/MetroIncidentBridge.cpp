#include "MetroIncidentBridge.h"

#include "Engine/GameInstance.h"
#include "Map/Events/IncidentDefinition.h"
#include "MetroNetworkDefinition.h"
#include "MetroNetworkSubsystem.h"
#include "ShipWorldTags.h"

namespace MetroIncidentBridgePrivate
{
	static const FName CutReason(TEXT("ShipIncidents"));

	static FName TrainKey(FName Id) { return FName(*FString::Printf(TEXT("Train.%s"), *Id.ToString())); }
	static FName TrackKey(FName Id) { return FName(*FString::Printf(TEXT("Track.%s"), *Id.ToString())); }
}

void UMetroIncidentBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UIncidentManager* Incidents = Collection.InitializeDependency<UIncidentManager>();
	UMetroNetworkSubsystem* Metro = Collection.InitializeDependency<UMetroNetworkSubsystem>();
	Super::Initialize(Collection);

	if (Incidents)
	{
		Incidents->OnIncidentTriggered.AddDynamic(this, &UMetroIncidentBridge::HandleIncidentTriggered);
		Incidents->OnIncidentEscalated.AddDynamic(this, &UMetroIncidentBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.AddDynamic(this, &UMetroIncidentBridge::HandleIncidentResolved);
		Incidents->OnIncidentsRestored.AddDynamic(this, &UMetroIncidentBridge::HandleIncidentsRestored);
		BoundIncidents = Incidents;
	}
	if (Metro)
	{
		Metro->OnNetworkChanged.AddDynamic(this, &UMetroIncidentBridge::HandleNetworkChanged);
		Metro->OnNetworkRestored.AddDynamic(this, &UMetroIncidentBridge::HandleIncidentsRestored);
		BoundMetro = Metro;
	}
	RefreshPowerAndCuts();
	SyncIncidents();
}

void UMetroIncidentBridge::Deinitialize()
{
	if (UIncidentManager* Incidents = BoundIncidents.Get())
	{
		Incidents->OnIncidentTriggered.RemoveDynamic(this, &UMetroIncidentBridge::HandleIncidentTriggered);
		Incidents->OnIncidentEscalated.RemoveDynamic(this, &UMetroIncidentBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.RemoveDynamic(this, &UMetroIncidentBridge::HandleIncidentResolved);
		Incidents->OnIncidentsRestored.RemoveDynamic(this, &UMetroIncidentBridge::HandleIncidentsRestored);
	}
	if (UMetroNetworkSubsystem* Metro = BoundMetro.Get())
	{
		Metro->OnNetworkChanged.RemoveDynamic(this, &UMetroIncidentBridge::HandleNetworkChanged);
		Metro->OnNetworkRestored.RemoveDynamic(this, &UMetroIncidentBridge::HandleIncidentsRestored);
	}
	BoundIncidents.Reset();
	BoundMetro.Reset();
	RaisedIncidents.Reset();
	Super::Deinitialize();
}

bool UMetroIncidentBridge::IsLoadingSave() const
{
	const UIncidentManager* Incidents = BoundIncidents.Get();
	return Incidents && Incidents->IsRestoring();
}

void UMetroIncidentBridge::HandleIncidentTriggered(FShipIncident Incident)
{
	if (IsLoadingSave())
	{
		return; // damages nothing twice: HandleIncidentsRestored catches up
	}
	RefreshPowerAndCuts();

	UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	const UMetroNetworkDefinition* Network = Metro ? Metro->GetNetwork() : nullptr;
	if (!Network || bSyncing)
	{
		return;
	}
	const bool bDamaging = DamagingIncidents.ContainsByPredicate([&](const FGameplayTag& Tag) { return Tag.IsValid() && Incident.IncidentTag.MatchesTag(Tag); });
	if (!bDamaging)
	{
		return;
	}
	// The tracks inside the incident's zone (a whole-ship incident reaches them all).
	for (const FMetroSegmentDef& Segment : Network->Segments)
	{
		if (!Incident.AffectedZone.IsValid() || (Segment.Zone.IsValid() && Segment.Zone.MatchesTag(Incident.AffectedZone)))
		{
			Metro->DamageSegment(Segment.Id);
		}
	}
}

void UMetroIncidentBridge::HandleIncidentResolved(FShipIncident Incident)
{
	if (IsLoadingSave())
	{
		return; // nobody repaired it
	}
	RefreshPowerAndCuts();
	if (bSyncing)
	{
		return;
	}

	// One of ours resolved elsewhere (a Dispatch repair team, the console): repair what it stood for.
	const FName* Key = RaisedIncidents.FindKey(Incident.IncidentID);
	UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	if (!Key || !Metro)
	{
		return;
	}
	const FName KeyName = *Key;
	const FString KeyString = KeyName.ToString();
	RaisedIncidents.Remove(KeyName);

	TGuardValue<bool> Guard(bSyncing, true);
	FString Id;
	if (KeyString.Split(TEXT("."), nullptr, &Id) && KeyString.StartsWith(TEXT("Train.")))
	{
		Metro->RepairTrain(FName(*Id));
	}
	else if (KeyString.Split(TEXT("."), nullptr, &Id))
	{
		Metro->RepairSegment(FName(*Id));
	}
}

void UMetroIncidentBridge::HandleIncidentsRestored()
{
	// Incidents and network may come back from a save in any order: start from the live state.
	RaisedIncidents.Reset();
	RefreshPowerAndCuts();
	SyncIncidents();
}

void UMetroIncidentBridge::HandleNetworkChanged()
{
	if (!bSyncing && !IsLoadingSave())
	{
		SyncIncidents();
	}
}

void UMetroIncidentBridge::RefreshPowerAndCuts()
{
	UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	const UIncidentManager* Incidents = BoundIncidents.Get();
	const UMetroNetworkDefinition* Network = Metro ? Metro->GetNetwork() : nullptr;
	if (!Network || !Incidents)
	{
		return;
	}
	for (const FMetroStationDef& Station : Network->Stations)
	{
		if (Station.Zone.IsValid())
		{
			Metro->SetStationPowered(Station.Id, !Incidents->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, Station.Zone));
		}
	}
	for (const FMetroSegmentDef& Segment : Network->Segments)
	{
		if (Segment.Zone.IsValid())
		{
			Metro->SetSegmentCut(Segment.Id, MetroIncidentBridgePrivate::CutReason,
				Incidents->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Transit, Segment.Zone));
		}
	}
}

FGameplayTag UMetroIncidentBridge::ZoneOfSegment(FName SegmentId) const
{
	const UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	const UMetroNetworkDefinition* Network = Metro ? Metro->GetNetwork() : nullptr;
	const FMetroSegmentDef* Segment = Network ? Network->FindSegment(SegmentId) : nullptr;
	return (Segment && Segment->Zone.IsValid()) ? Segment->Zone : FallbackZone;
}

void UMetroIncidentBridge::SyncIncidents()
{
	UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	UIncidentManager* Incidents = BoundIncidents.Get();
	if (!Metro || !Incidents || !Metro->GetNetwork() || bSyncing)
	{
		return;
	}
	TGuardValue<bool> Guard(bSyncing, true);

	// What should have an incident now.
	TMap<FName, TPair<FGameplayTag, FGameplayTag>> Wanted; // key -> (incident tag, zone)
	if (BreakdownIncidentTag.IsValid())
	{
		for (const FMetroTrainStatus& Train : Metro->GetTrains())
		{
			if (Train.bBrokenDown)
			{
				Wanted.Add(MetroIncidentBridgePrivate::TrainKey(Train.Id), TPair<FGameplayTag, FGameplayTag>(BreakdownIncidentTag, ZoneOfSegment(Train.BrokenOnSegment)));
			}
		}
	}
	if (TrackDamageIncidentTag.IsValid())
	{
		for (const FMetroSegmentStatus& Segment : Metro->GetSegments())
		{
			if (Segment.State == EMetroSegmentState::Damaged)
			{
				Wanted.Add(MetroIncidentBridgePrivate::TrackKey(Segment.Id), TPair<FGameplayTag, FGameplayTag>(TrackDamageIncidentTag, ZoneOfSegment(Segment.Id)));
			}
		}
	}

	// Repaired on site: resolve their incidents.
	TArray<FName> Stale;
	for (const TPair<FName, FGuid>& Entry : RaisedIncidents)
	{
		FShipIncident Existing;
		if (!Wanted.Contains(Entry.Key) || !Incidents->GetIncident(Entry.Value, Existing))
		{
			Stale.Add(Entry.Key);
		}
	}
	for (const FName& Key : Stale)
	{
		const FGuid Id = RaisedIncidents.FindAndRemoveChecked(Key);
		FShipIncident Existing;
		if (Incidents->GetIncident(Id, Existing) && !Existing.bIsResolved)
		{
			Incidents->ResolveIncident(Id);
		}
	}

	// Adopt the incidents a save brought back (same tag and zone, not taken yet), raise the rest.
	TSet<FGuid> Taken;
	for (const TPair<FName, FGuid>& Entry : RaisedIncidents)
	{
		Taken.Add(Entry.Value);
	}
	const TArray<FShipIncident> Active = Incidents->GetActiveIncidents();
	for (const TPair<FName, TPair<FGameplayTag, FGameplayTag>>& Entry : Wanted)
	{
		if (RaisedIncidents.Contains(Entry.Key))
		{
			continue;
		}
		const FShipIncident* Match = Active.FindByPredicate([&](const FShipIncident& Incident)
		{
			return !Taken.Contains(Incident.IncidentID) && Incident.IncidentTag == Entry.Value.Key && Incident.AffectedZone == Entry.Value.Value;
		});
		if (Match)
		{
			RaisedIncidents.Add(Entry.Key, Match->IncidentID);
			Taken.Add(Match->IncidentID);
			continue;
		}
		const bool bTrain = Entry.Key.ToString().StartsWith(TEXT("Train."));
		RaiseIncident(Entry.Key, Entry.Value.Key, bTrain ? BreakdownDefinition : TrackDamageDefinition, Entry.Value.Value);
		if (const FGuid* Raised = RaisedIncidents.Find(Entry.Key))
		{
			Taken.Add(*Raised);
		}
	}

	// Our incident types left with nothing behind them (a save from before a repair): resolve.
	for (const FShipIncident& Incident : Active)
	{
		const bool bOurs = (BreakdownIncidentTag.IsValid() && Incident.IncidentTag == BreakdownIncidentTag)
			|| (TrackDamageIncidentTag.IsValid() && Incident.IncidentTag == TrackDamageIncidentTag);
		if (bOurs && !Taken.Contains(Incident.IncidentID))
		{
			Incidents->ResolveIncident(Incident.IncidentID);
		}
	}
}

void UMetroIncidentBridge::RaiseIncident(FName Key, const FGameplayTag& Tag, const TSoftObjectPtr<UIncidentDefinition>& Definition, const FGameplayTag& Zone)
{
	UIncidentManager* Incidents = BoundIncidents.Get();
	if (!Incidents)
	{
		return;
	}
	FGuid Id;
	if (UIncidentDefinition* Loaded = Definition.LoadSynchronous())
	{
		Id = Incidents->TriggerIncidentFromDefinition(Loaded, Zone);
	}
	else
	{
		FShipIncident Incident;
		Incident.IncidentTag = Tag;
		Incident.AffectedZone = Zone;
		Incident.Severity = Severity;
		// No affected system: the line must not hold itself because of its own breakdown.
		Id = Incidents->TriggerIncident(Incident);
	}
	if (Id.IsValid())
	{
		RaisedIncidents.Add(Key, Id);
	}
}
