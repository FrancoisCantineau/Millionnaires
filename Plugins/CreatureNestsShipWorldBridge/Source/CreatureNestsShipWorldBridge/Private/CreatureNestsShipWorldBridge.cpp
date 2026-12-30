#include "CreatureNestsShipWorldBridge.h"

#include "CreatureNestSubsystem.h"
#include "CreatureNestsTags.h"
#include "ShipWorldTags.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/GameInstance.h"

namespace CreatureNestsShipWorldBridgePrivate
{
	const FName DarkSource(TEXT("ShipWorld.Dark"));
}

void UCreatureNestsShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UCreatureNestSubsystem* Nests = Collection.InitializeDependency<UCreatureNestSubsystem>();
	UIncidentManager* Incidents = Collection.InitializeDependency<UIncidentManager>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Super::Initialize(Collection);

	BoundNests = Nests;
	BoundIncidents = Incidents;
	if (Incidents)
	{
		Incidents->OnIncidentTriggered.AddDynamic(this, &UCreatureNestsShipWorldBridge::HandleIncidentChanged);
		Incidents->OnIncidentResolved.AddDynamic(this, &UCreatureNestsShipWorldBridge::HandleIncidentChanged);
		Incidents->OnIncidentsRestored.AddDynamic(this, &UCreatureNestsShipWorldBridge::HandleIncidentsRestored);
	}
	if (Clock)
	{
		Clock->OnHourChanged.AddDynamic(this, &UCreatureNestsShipWorldBridge::HandleHourChanged);
		bClockBound = true;
	}
}

void UCreatureNestsShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* Incidents = BoundIncidents.Get())
	{
		Incidents->OnIncidentTriggered.RemoveDynamic(this, &UCreatureNestsShipWorldBridge::HandleIncidentChanged);
		Incidents->OnIncidentResolved.RemoveDynamic(this, &UCreatureNestsShipWorldBridge::HandleIncidentChanged);
		Incidents->OnIncidentsRestored.RemoveDynamic(this, &UCreatureNestsShipWorldBridge::HandleIncidentsRestored);
	}
	if (bClockBound)
	{
		if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
		{
			Clock->OnHourChanged.RemoveDynamic(this, &UCreatureNestsShipWorldBridge::HandleHourChanged);
		}
		bClockBound = false;
	}
	if (UCreatureNestSubsystem* Nests = BoundNests.Get())
	{
		for (const FGameplayTag& Zone : DarkZones)
		{
			Nests->SetZoneGrowthModifier(Zone, CreatureNestsShipWorldBridgePrivate::DarkSource, 1.f);
		}
	}
	DarkZones.Reset();
	BoundNests.Reset();
	BoundIncidents.Reset();
	Super::Deinitialize();
}

void UCreatureNestsShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshDarkZones();
}

void UCreatureNestsShipWorldBridge::HandleIncidentsRestored()
{
	RefreshDarkZones();
}

void UCreatureNestsShipWorldBridge::RefreshDarkZones()
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	const UIncidentManager* Incidents = BoundIncidents.Get();
	if (!Nests || !Incidents)
	{
		return;
	}
	TSet<FGameplayTag> Now;
	for (const FShipIncident& Incident : Incidents->GetActiveIncidents())
	{
		// Ship-wide incidents (no zone) are left out: they would speed up every nest at once.
		if (!Incident.bIsResolved && Incident.AffectedZone.IsValid()
			&& UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Light, Incident.AffectedZone))
		{
			Now.Add(Incident.AffectedZone);
		}
	}
	for (const FGameplayTag& Zone : Now)
	{
		Nests->SetZoneGrowthModifier(Zone, CreatureNestsShipWorldBridgePrivate::DarkSource, DarkGrowthMultiplier);
	}
	for (const FGameplayTag& Zone : DarkZones)
	{
		if (!Now.Contains(Zone))
		{
			Nests->SetZoneGrowthModifier(Zone, CreatureNestsShipWorldBridgePrivate::DarkSource, 1.f);
		}
	}
	DarkZones = MoveTemp(Now);
}

void UCreatureNestsShipWorldBridge::HandleHourChanged(int32 NewHour, int32 Day)
{
	UCreatureNestSubsystem* Nests = BoundNests.Get();
	const UIncidentManager* Incidents = BoundIncidents.Get();
	const FGameplayTag FireTag = FGameplayTag::RequestGameplayTag(FireIncidentTag, /*ErrorIfNotFound*/ false);
	if (!Nests || !Incidents || !FireTag.IsValid() || FireDamagePerHour <= 0.f)
	{
		return;
	}
	for (const FShipIncident& Incident : Incidents->GetActiveIncidents())
	{
		if (!Incident.bIsResolved && Incident.AffectedZone.IsValid() && Incident.IncidentTag.MatchesTag(FireTag))
		{
			const float Severity = static_cast<float>(static_cast<int32>(Incident.Severity) + 1);
			Nests->DamageNestsInZone(Incident.AffectedZone, FireDamagePerHour * Severity, CreatureNestsTags::Damage_Fire);
		}
	}
}
