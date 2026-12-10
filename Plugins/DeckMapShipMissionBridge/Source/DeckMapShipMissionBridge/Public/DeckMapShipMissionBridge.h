#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapShipMissionBridge.generated.h"

/**
 * PROJECT GLUE between ShipMission and DeckMap (source "Mission"). While a mission runs:
 * - every pending objective (UMissionObjectiveComponent) is a marker at its actor;
 * - the route leads to the nearest pending objective, then, once all are done, to the return area
 *   (AMissionAreaVolume whose AreaTag is the mission's ReturnAreaTag).
 * Refreshed a few times per second. Disable the plugin and the maps ignore missions.
 */
UCLASS()
class DECKMAPSHIPMISSIONBRIDGE_API UDeckMapShipMissionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Seconds between two refreshes. */
	float RefreshInterval = 0.5f;

	/** Route priority of mission targets (a UDeckMapTargetComponent with a higher one wins). */
	int32 RoutePriority = 50;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();

	FTimerHandle RefreshTimer;
};
