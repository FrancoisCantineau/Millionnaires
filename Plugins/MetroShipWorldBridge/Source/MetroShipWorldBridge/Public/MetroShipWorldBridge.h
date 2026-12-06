#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "MetroShipWorldBridge.generated.h"

class UMetroLineComponent;

/**
 * PROJECT GLUE between Metro and ShipWorld. Every metro line whose ZoneType is reached by an
 * active incident affecting transit (Incident.AffectsSystem.Transit, e.g. a power cut) is held;
 * it is released when the last such incident resolves. Zones are hierarchical, as for lamps.
 * Disable this plugin and trains simply ignore incidents.
 */
UCLASS()
class METROSHIPWORLDBRIDGE_API UMetroShipWorldBridge : public UWorldSubsystem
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

	void HandleLineBeginPlay(UMetroLineComponent* Line);

	/** Re-evaluates one line against the incidents currently active. */
	void RefreshLine(UMetroLineComponent* Line) const;

	/** Re-evaluates every line of this world. */
	void RefreshAllLines() const;

	UIncidentManager* GetIncidentManager() const;

	TWeakObjectPtr<UIncidentManager> BoundIncidentManager;
	FDelegateHandle LineBeginPlayHandle;
};
