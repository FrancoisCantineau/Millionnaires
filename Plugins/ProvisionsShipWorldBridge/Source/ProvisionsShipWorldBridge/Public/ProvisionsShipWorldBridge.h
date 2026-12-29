#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProvisionsShipWorldBridge.generated.h"

class UProvisionsSubsystem;

/** Project Settings > Game > Provisions: Ship World. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Provisions: Ship World"))
class PROVISIONSSHIPWORLDBRIDGE_API UProvisionsShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Incidents that warm the cold stores they reach, even with power. */
	UPROPERTY(Config, EditAnywhere, Category = "Provisions")
	FGameplayTagContainer CoolingIncidents;
};

/**
 * PROJECT GLUE between Provisions and ShipWorld: a power cut or a cooling failure in the zone of a cold
 * store breaks the cold chain until it is repaired. Disable this plugin: cold stores always stay cold.
 */
UCLASS()
class PROVISIONSSHIPWORLDBRIDGE_API UProvisionsShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	void Refresh(bool bAnnounce);

	TWeakObjectPtr<UIncidentManager> Incidents;
	TWeakObjectPtr<UProvisionsSubsystem> Provisions;
};
