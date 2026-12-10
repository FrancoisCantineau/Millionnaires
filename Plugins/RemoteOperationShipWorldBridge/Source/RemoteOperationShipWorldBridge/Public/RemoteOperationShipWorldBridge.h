#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "RemoteOperationShipWorldBridge.generated.h"

class UActorComponent;

/**
 * PROJECT GLUE between RemoteOperation and ShipWorld.
 *  - A remote port (control station, plug) or radio relay belongs to the zone named by one of its
 *    actor's tags (for example "Zone.Quarter.Deck2"). Actors without a zone tag are left alone.
 *  - While a power cut reaches that zone (Incident.AffectsSystem.Power), the port / relay is switched
 *    off: links through it drop, the station's screen goes dark. It comes back with the power.
 *  - Only what this bridge switched off is switched on again (a port a designer turned off stays off).
 * Disable this plugin: stations and relays keep working through power cuts.
 */
UCLASS()
class REMOTEOPERATIONSHIPWORLDBRIDGE_API URemoteOperationShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Re-reads the power of every port and relay of this world. */
	void Refresh();

	/** The zone of an actor: the first actor tag that is a registered gameplay tag under "Zone". */
	static FGameplayTag FindActorZone(const AActor* Actor);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	/** Returns the wanted power of Component (true = leave it as it is). */
	bool IsZonePowered(const UActorComponent* Component) const;

	template <typename TComponent>
	void RefreshAll();

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;

	/** Ports / relays this bridge switched off. */
	TSet<TWeakObjectPtr<UActorComponent>> SwitchedOff;
};
