#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "DeckMapShipWorldBridge.generated.h"

/**
 * PROJECT GLUE between ShipWorld and DeckMap: every active incident with a zone becomes a zone state
 * on the maps (source "ShipWorld"). Power / light cuts darken the zone, any other incident makes it
 * pulse red. Re-evaluated on every incident change. Disable the plugin and the maps ignore incidents.
 */
UCLASS()
class DECKMAPSHIPWORLDBRIDGE_API UDeckMapShipWorldBridge : public UWorldSubsystem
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

	void RefreshZoneStates();

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
};
