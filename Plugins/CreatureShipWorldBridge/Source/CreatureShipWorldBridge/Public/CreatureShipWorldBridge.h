#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "CreatureShipWorldBridge.generated.h"

/**
 * PROJECT GLUE between CreatureAI and ShipWorld.
 *  - Every active incident that darkens lights (Incident.AffectsSystem.Light) in the zone of a
 *    creature territory raises the director's aggression (+AggressionPerDarkTerritory each, up to
 *    MaxBoost) and wakes the creatures of that territory: they feel the player at once.
 *  - The lights themselves need no glue: Light Sense reads the real lamp state, so a power cut
 *    frees light-bound creatures and hides the stalker by itself.
 * Disable this plugin and creatures ignore incidents (except through the light).
 */
UCLASS()
class CREATURESHIPWORLDBRIDGE_API UCreatureShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Aggression added per territory left in the dark. */
	float AggressionPerDarkTerritory = 0.15f;

	/** Cap of the total boost. */
	float MaxBoost = 0.3f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	void Refresh();

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
};
