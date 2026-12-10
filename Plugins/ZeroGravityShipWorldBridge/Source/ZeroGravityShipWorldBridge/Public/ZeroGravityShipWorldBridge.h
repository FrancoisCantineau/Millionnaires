#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "ZeroGravityTypes.h"
#include "ZeroGravityShipWorldBridge.generated.h"

/**
 * PROJECT GLUE between ZeroGravity and ShipWorld.
 *  - Every active incident whose AffectedSystems hold Incident.AffectsSystem.Gravity asks for a
 *    gravity state on its zone (empty zone = whole ship): Minor = Unstable, Major and Critical = Off.
 *    A gravity incident that escalates therefore goes from "it cuts in and out" to "it is gone".
 *  - Resolving the incident (Gravity Generator Panel, a linked mission, the console) gives the
 *    gravity back at once: everything in the air falls.
 *  - Saved incidents are re-applied on load (the gravity requests themselves are not saved).
 *  - Incidents have no floor here: a zero gravity volume belongs to a zone, not to a deck.
 * The dashboard and the deck map already show the incident like any other.
 * Disable this plugin and incidents never touch the gravity (volumes keep their own default).
 */
UCLASS()
class ZEROGRAVITYSHIPWORLDBRIDGE_API UZeroGravityShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Re-reads every incident and updates the gravity requests. */
	void Refresh();

	/** Gravity state asked for an incident of this severity. */
	static EZeroGravityState StateForSeverity(EShipIncidentSeverity Severity);

	/** Source name of this bridge's requests in UZeroGravitySubsystem. */
	static const FName RequestSource;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;

	/** What this bridge asked for last time, per zone (to clear what is no longer wanted without
	 *  touching what stays: clearing everything then asking again would make gravity blink). */
	TMap<FGameplayTag, EZeroGravityState> AppliedStates;
};
