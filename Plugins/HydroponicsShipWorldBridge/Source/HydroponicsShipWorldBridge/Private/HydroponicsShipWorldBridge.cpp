#include "HydroponicsShipWorldBridge.h"

#include "HydroponicsSubsystem.h"
#include "NativeGameplayTags.h"

// Named by the default rules (the project lists them too). Native so the defaults never look tags up too early.
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_HydroponicsShip_Incident_Water, "Incident.Water");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_HydroponicsShip_Incident_Fire, "Incident.Fire");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_HydroponicsShip_Incident_HullBreach, "Incident.HullBreach");

namespace HydroponicsShipWorldBridgePrivate
{
	const FName Source(TEXT("ShipWorld"));
}

UHydroponicsShipWorldSettings::UHydroponicsShipWorldSettings()
{
	WaterIncidents.AddTag(TAG_HydroponicsShip_Incident_Water);

	FHydroIncidentDamage Fire;
	Fire.IncidentTag = TAG_HydroponicsShip_Incident_Fire;
	Fire.CropDamage = 0.6f;
	DamageRules.Add(Fire);

	FHydroIncidentDamage Breach;
	Breach.IncidentTag = TAG_HydroponicsShip_Incident_HullBreach;
	Breach.CropDamage = 0.4f;
	DamageRules.Add(Breach);
}

void UHydroponicsShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UIncidentManager* Manager = Collection.InitializeDependency<UIncidentManager>();
	Farms = Collection.InitializeDependency<UHydroponicsSubsystem>();
	Super::Initialize(Collection);

	Incidents = Manager;
	if (Manager)
	{
		Manager->OnIncidentTriggered.AddDynamic(this, &UHydroponicsShipWorldBridge::HandleIncidentTriggered);
		Manager->OnIncidentResolved.AddDynamic(this, &UHydroponicsShipWorldBridge::HandleIncidentResolved);
		Manager->OnIncidentsRestored.AddDynamic(this, &UHydroponicsShipWorldBridge::HandleIncidentsRestored);
	}
	RefreshConditions();
}

void UHydroponicsShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* Manager = Incidents.Get())
	{
		Manager->OnIncidentTriggered.RemoveDynamic(this, &UHydroponicsShipWorldBridge::HandleIncidentTriggered);
		Manager->OnIncidentResolved.RemoveDynamic(this, &UHydroponicsShipWorldBridge::HandleIncidentResolved);
		Manager->OnIncidentsRestored.RemoveDynamic(this, &UHydroponicsShipWorldBridge::HandleIncidentsRestored);
	}
	Incidents.Reset();
	Farms.Reset();
	DamageDone.Reset();
	Super::Deinitialize();
}

void UHydroponicsShipWorldBridge::RefreshConditions()
{
	const UIncidentManager* Manager = Incidents.Get();
	UHydroponicsSubsystem* Hydroponics = Farms.Get();
	if (!Manager || !Hydroponics)
	{
		return;
	}
	const FGameplayTagContainer& WaterIncidents = GetDefault<UHydroponicsShipWorldSettings>()->WaterIncidents;
	const TArray<FShipIncident> Active = Manager->GetActiveIncidents();
	for (const FGameplayTag& Zone : Hydroponics->GetFarmZones())
	{
		bool bWater = true;
		for (const FShipIncident& Incident : Active)
		{
			if (!Incident.bIsResolved && Incident.IncidentTag.MatchesAny(WaterIncidents) && UIncidentManager::DoesIncidentAffect(Incident, FGameplayTag(), Zone))
			{
				bWater = false;
				break;
			}
		}
		Hydroponics->SetPower(Zone, HydroponicsShipWorldBridgePrivate::Source, !Manager->IsPowerCut(Zone));
		Hydroponics->SetWaterSupply(Zone, HydroponicsShipWorldBridgePrivate::Source, bWater);
	}
}

void UHydroponicsShipWorldBridge::HandleIncidentTriggered(FShipIncident Incident)
{
	const UIncidentManager* Manager = Incidents.Get();
	if (!Manager || Manager->IsRestoring())
	{
		return; // see HandleIncidentsRestored
	}
	RefreshConditions();
	UHydroponicsSubsystem* Hydroponics = Farms.Get();
	if (!Hydroponics || DamageDone.Contains(Incident.IncidentID))
	{
		return;
	}
	DamageDone.Add(Incident.IncidentID);
	for (const FHydroIncidentDamage& Rule : GetDefault<UHydroponicsShipWorldSettings>()->DamageRules)
	{
		if (!Rule.IncidentTag.IsValid() || !Incident.IncidentTag.MatchesTag(Rule.IncidentTag))
		{
			continue;
		}
		for (const FGameplayTag& Zone : Hydroponics->GetFarmZones())
		{
			if (UIncidentManager::DoesIncidentAffect(Incident, FGameplayTag(), Zone))
			{
				Hydroponics->DamageCrops(Zone, Rule.CropDamage);
			}
		}
		break;
	}
}

void UHydroponicsShipWorldBridge::HandleIncidentResolved(FShipIncident Incident)
{
	const UIncidentManager* Manager = Incidents.Get();
	if (Manager && !Manager->IsRestoring())
	{
		DamageDone.Remove(Incident.IncidentID);
		RefreshConditions();
	}
}

void UHydroponicsShipWorldBridge::HandleIncidentsRestored()
{
	// The crops of the save already took their damage.
	DamageDone.Reset();
	if (const UIncidentManager* Manager = Incidents.Get())
	{
		for (const FShipIncident& Incident : Manager->GetActiveIncidents())
		{
			DamageDone.Add(Incident.IncidentID);
		}
	}
	RefreshConditions();
}
