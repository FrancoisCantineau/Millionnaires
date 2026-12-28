#include "RepairPointsShipWorldBridge.h"

#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "Engine/World.h"

namespace RepairPointsShipWorldPrivate
{
	static const FName Source(TEXT("ShipWorld"));
}

bool URepairPointsShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URepairPointsShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UIncidentManager* Manager = UIncidentManager::Get(&InWorld))
	{
		Incidents = Manager;
		Manager->OnIncidentTriggered.AddDynamic(this, &URepairPointsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentResolved.AddDynamic(this, &URepairPointsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentsRestored.AddDynamic(this, &URepairPointsShipWorldBridge::HandleIncidentsRestored);
	}
	if (URepairPointsSubsystem* Points = InWorld.GetSubsystem<URepairPointsSubsystem>())
	{
		RegisteredHandle = Points->OnPointRegistered.AddUObject(this, &URepairPointsShipWorldBridge::HandlePointRegistered);
		RepairedHandle = Points->OnPointRepaired.AddUObject(this, &URepairPointsShipWorldBridge::HandlePointRepaired);
	}
	RefreshAll();
}

void URepairPointsShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* Manager = Incidents.Get())
	{
		Manager->OnIncidentTriggered.RemoveDynamic(this, &URepairPointsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentResolved.RemoveDynamic(this, &URepairPointsShipWorldBridge::HandleIncidentChanged);
		Manager->OnIncidentsRestored.RemoveDynamic(this, &URepairPointsShipWorldBridge::HandleIncidentsRestored);
	}
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->OnPointRegistered.Remove(RegisteredHandle);
		Points->OnPointRepaired.Remove(RepairedHandle);
	}
	Super::Deinitialize();
}

void URepairPointsShipWorldBridge::HandleIncidentChanged(FShipIncident /*Incident*/)
{
	RefreshAll();
}

void URepairPointsShipWorldBridge::HandleIncidentsRestored()
{
	RefreshAll();
}

void URepairPointsShipWorldBridge::HandlePointRegistered(URepairPointComponent* Point)
{
	RefreshPoint(Point);
}

void URepairPointsShipWorldBridge::HandlePointRepaired(URepairPointComponent* Point, AActor* /*Worker*/)
{
	UIncidentManager* Manager = Incidents.Get();
	if (Manager && Point && Point->ProblemTag.IsValid())
	{
		Manager->ResolveIncidentsMatching(Point->ProblemTag, Point->Zone, true);
	}
}

void URepairPointsShipWorldBridge::RefreshAll()
{
	if (const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		for (URepairPointComponent* Point : Points->GetPoints())
		{
			RefreshPoint(Point);
		}
	}
}

void URepairPointsShipWorldBridge::RefreshPoint(URepairPointComponent* Point) const
{
	const UIncidentManager* Manager = Incidents.Get();
	if (!Manager || !Point || !Point->ProblemTag.IsValid())
	{
		return;
	}
	// Exactly the incidents HandlePointRepaired resolves.
	const bool bNeeded = Manager->GetActiveIncidents().ContainsByPredicate([Point](const FShipIncident& Incident)
	{
		return Incident.IncidentTag.MatchesTag(Point->ProblemTag)
			&& (!Point->Zone.IsValid() || Incident.AffectedZone.MatchesTag(Point->Zone));
	});
	Point->SetNeeded(RepairPointsShipWorldPrivate::Source, bNeeded);
}
