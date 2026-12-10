#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "ServiceShipWorldBridge.generated.h"

class UServiceAutomatonComponent;

/**
 * PROJECT GLUE between ServiceAutomata and ShipWorld.
 * An automaton has the mains while no power cut (UIncidentManager::IsPowerCut) reaches its
 * zone and deck (UServiceAutomatonComponent::GetCurrentPowerZone / PowerFloor). Automata without
 * a zone never lose the mains. Checked when an automaton starts, on every incident change, after
 * a load, and every second for robots that track the zone they walk in.
 * Disable this plugin and automata ignore the ship's power.
 */
UCLASS()
class SERVICESHIPWORLDBRIDGE_API UServiceShipWorldBridge : public UWorldSubsystem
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

	void RefreshAll(bool bOnlyTracking = false);
	void Apply(UServiceAutomatonComponent* Automaton) const;
	void RefreshTracking();

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
	FDelegateHandle RegisteredHandle;
	FTimerHandle TrackingTimer;
};
