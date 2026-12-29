#include "ProvisionsShipWorldBridge.h"

#include "ProvisionsSubsystem.h"

namespace ProvisionsShipWorldBridgePrivate
{
	const FName Source(TEXT("ShipWorld"));
}

void UProvisionsShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UIncidentManager* Manager = Collection.InitializeDependency<UIncidentManager>();
	Provisions = Collection.InitializeDependency<UProvisionsSubsystem>();
	Super::Initialize(Collection);

	Incidents = Manager;
	if (Manager)
	{
		Manager->OnIncidentTriggered.AddDynamic(this, &UProvisionsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentResolved.AddDynamic(this, &UProvisionsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentsRestored.AddDynamic(this, &UProvisionsShipWorldBridge::HandleIncidentsRestored);
	}
	Refresh(false);
}

void UProvisionsShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* Manager = Incidents.Get())
	{
		Manager->OnIncidentTriggered.RemoveDynamic(this, &UProvisionsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentResolved.RemoveDynamic(this, &UProvisionsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentsRestored.RemoveDynamic(this, &UProvisionsShipWorldBridge::HandleIncidentsRestored);
	}
	Incidents.Reset();
	Provisions.Reset();
	Super::Deinitialize();
}

void UProvisionsShipWorldBridge::HandleIncidentChanged(FShipIncident /*Incident*/)
{
	const UIncidentManager* Manager = Incidents.Get();
	if (Manager && !Manager->IsRestoring())
	{
		Refresh(true);
	}
}

void UProvisionsShipWorldBridge::HandleIncidentsRestored()
{
	Refresh(false);
}

void UProvisionsShipWorldBridge::Refresh(bool bAnnounce)
{
	const UIncidentManager* Manager = Incidents.Get();
	UProvisionsSubsystem* Food = Provisions.Get();
	if (!Manager || !Food)
	{
		return;
	}
	const FGameplayTagContainer ColdZones = Food->GetColdZones();
	const FGameplayTagContainer& CoolingIncidents = GetDefault<UProvisionsShipWorldSettings>()->CoolingIncidents;
	const TArray<FShipIncident> Active = Manager->GetActiveIncidents();
	for (const FGameplayTag& Zone : ColdZones)
	{
		const bool bBroken = Manager->IsPowerCut(Zone) || Active.ContainsByPredicate([&](const FShipIncident& Incident)
		{
			return !Incident.bIsResolved && Incident.IncidentTag.MatchesAny(CoolingIncidents) && UIncidentManager::DoesIncidentAffect(Incident, FGameplayTag(), Zone);
		});
		Food->SetColdPower(Zone, ProvisionsShipWorldBridgePrivate::Source, !bBroken, bAnnounce);
	}
}
