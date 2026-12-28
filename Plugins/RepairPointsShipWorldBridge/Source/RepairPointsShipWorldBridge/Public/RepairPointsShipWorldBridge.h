#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "RepairPointsShipWorldBridge.generated.h"

class URepairPointComponent;

/**
 * PROJECT GLUE between RepairPoints and ShipWorld, for the points that have a Problem Tag:
 * - broken while an incident of that kind lasts in their Zone (sub-zones included; no Zone = anywhere);
 * - once repaired, those incidents are resolved: the power comes back, the alarm stops.
 * Disable this plugin: incidents no longer break repair points, and repairs no longer end incidents.
 */
UCLASS()
class REPAIRPOINTSSHIPWORLDBRIDGE_API URepairPointsShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	void HandlePointRegistered(URepairPointComponent* Point);
	void HandlePointRepaired(URepairPointComponent* Point, AActor* Worker);

	void RefreshAll();
	void RefreshPoint(URepairPointComponent* Point) const;

	TWeakObjectPtr<UIncidentManager> Incidents;
	FDelegateHandle RegisteredHandle;
	FDelegateHandle RepairedHandle;
};
