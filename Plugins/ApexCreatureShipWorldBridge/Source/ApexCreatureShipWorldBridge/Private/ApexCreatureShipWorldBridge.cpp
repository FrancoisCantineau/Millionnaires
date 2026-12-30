#include "ApexCreatureShipWorldBridge.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "ApexCreatureSubsystem.h"
#include "ShipWorldSettings.h"
#include "ShipWorldTags.h"

namespace ApexCreatureShipWorldBridgePrivate
{
	const FName DarkSource(TEXT("ShipWorld.Dark"));
	const FName NameSource(TEXT("ShipWorld.Names"));
	/** The zones of the Dispatch answer first: the dashboard names the ones they do not know. */
	constexpr int32 NamePriority = 0;
}

void UApexCreatureShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	UIncidentManager* Manager = Collection.InitializeDependency<UIncidentManager>();
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("ApexBlackouts"), this);
	}

	Apex = Subsystem;
	Incidents = Manager;
	if (Subsystem)
	{
		DrainedHandle = Subsystem->OnZoneDrainedNative.AddUObject(this, &UApexCreatureShipWorldBridge::HandleZoneDrained);
		Subsystem->AddZoneNameResolver(ApexCreatureShipWorldBridgePrivate::NameSource, ApexCreatureShipWorldBridgePrivate::NamePriority,
			[](const FGameplayTag& Zone)
			{
				const FShipZoneInfo* Info = GetDefault<UShipWorldSettings>()->FindZone(Zone);
				return Info ? Info->DisplayName : FText::GetEmpty();
			});
	}
	if (Manager)
	{
		Manager->OnIncidentTriggered.AddDynamic(this, &UApexCreatureShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentResolved.AddDynamic(this, &UApexCreatureShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentsRestored.AddDynamic(this, &UApexCreatureShipWorldBridge::HandleIncidentsRestored);
	}
}

FInstancedStruct UApexCreatureShipWorldBridge::CaptureState_Implementation() const
{
	FApexBlackoutSaveData Data;
	Data.Visit = BlackoutVisit;
	Data.Blackouts = BlackoutsThisVisit;
	return FInstancedStruct::Make(Data);
}

void UApexCreatureShipWorldBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FApexBlackoutSaveData* Data = InState.GetPtr<FApexBlackoutSaveData>())
	{
		BlackoutVisit = Data->Visit;
		BlackoutsThisVisit = Data->Blackouts;
	}
}

void UApexCreatureShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* Manager = Incidents.Get())
	{
		Manager->OnIncidentTriggered.RemoveDynamic(this, &UApexCreatureShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentResolved.RemoveDynamic(this, &UApexCreatureShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentsRestored.RemoveDynamic(this, &UApexCreatureShipWorldBridge::HandleIncidentsRestored);
	}
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnZoneDrainedNative.Remove(DrainedHandle);
		Subsystem->AddZoneNameResolver(ApexCreatureShipWorldBridgePrivate::NameSource, ApexCreatureShipWorldBridgePrivate::NamePriority, nullptr);
		for (const FGameplayTag& Zone : DarkZones)
		{
			Subsystem->SetZoneAttraction(Zone, ApexCreatureShipWorldBridgePrivate::DarkSource, 1.f);
		}
	}
	DarkZones.Reset();
	Apex.Reset();
	Incidents.Reset();
	Super::Deinitialize();
}

void UApexCreatureShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshDarkZones();
}

void UApexCreatureShipWorldBridge::HandleIncidentsRestored()
{
	RefreshDarkZones();
}

void UApexCreatureShipWorldBridge::RefreshDarkZones()
{
	UApexCreatureSubsystem* Subsystem = Apex.Get();
	const UIncidentManager* Manager = Incidents.Get();
	if (!Subsystem || !Manager)
	{
		return;
	}
	TSet<FGameplayTag> Now;
	for (const FShipIncident& Incident : Manager->GetActiveIncidents())
	{
		// Ship-wide incidents (no zone) are left out: they would leave it nowhere to go.
		if (!Incident.bIsResolved && Incident.AffectedZone.IsValid()
			&& UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Light, Incident.AffectedZone))
		{
			Now.Add(Incident.AffectedZone);
		}
	}
	for (const FGameplayTag& Zone : Now)
	{
		Subsystem->SetZoneAttraction(Zone, ApexCreatureShipWorldBridgePrivate::DarkSource, 0.f);
	}
	for (const FGameplayTag& Zone : DarkZones)
	{
		if (!Now.Contains(Zone))
		{
			Subsystem->SetZoneAttraction(Zone, ApexCreatureShipWorldBridgePrivate::DarkSource, 1.f);
		}
	}
	DarkZones = MoveTemp(Now);
}

void UApexCreatureShipWorldBridge::HandleZoneDrained(const FGameplayTag& Zone)
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UIncidentManager* Manager = Incidents.Get();
	if (!Subsystem || !Manager || !Zone.IsValid() || Manager->IsPowerCut(Zone))
	{
		return;
	}
	if (BlackoutVisit != Subsystem->GetVisitCount())
	{
		BlackoutVisit = Subsystem->GetVisitCount();
		BlackoutsThisVisit = 0;
	}
	const float Chance = Subsystem->GetSatiety() >= FedSatiety ? FedBlackoutChance : PassingBlackoutChance;
	if (BlackoutsThisVisit < MaxBlackoutsPerVisit && FMath::FRand() < Chance)
	{
		++BlackoutsThisVisit;
		Manager->CutPower(Zone);
	}
}
