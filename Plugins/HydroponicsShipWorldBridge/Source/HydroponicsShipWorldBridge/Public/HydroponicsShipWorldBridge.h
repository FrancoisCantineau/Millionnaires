#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HydroponicsShipWorldBridge.generated.h"

class UHydroponicsSubsystem;

/** An incident that hurts crops when it starts. */
USTRUCT(BlueprintType)
struct HYDROPONICSSHIPWORLDBRIDGE_API FHydroIncidentDamage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	FGameplayTag IncidentTag;

	/** Health lost by every growing bed, once (1 = all of it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CropDamage = 0.4f;
};

/** Project Settings > Game > Hydroponics: Ship World. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Hydroponics: Ship World"))
class HYDROPONICSSHIPWORLDBRIDGE_API UHydroponicsShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UHydroponicsShipWorldSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Incidents that stop the water of the farms they reach. */
	UPROPERTY(Config, EditAnywhere, Category = "Hydroponics")
	FGameplayTagContainer WaterIncidents;

	UPROPERTY(Config, EditAnywhere, Category = "Hydroponics", meta = (TitleProperty = "IncidentTag"))
	TArray<FHydroIncidentDamage> DamageRules;
};

/**
 * PROJECT GLUE between Hydroponics and ShipWorld: a power cut puts out the lights and the pumps of
 * the farms it reaches, a water incident stops their water, a fire or a breach hurts the crops once.
 * Disable this plugin and the farms never miss anything.
 */
UCLASS()
class HYDROPONICSSHIPWORLDBRIDGE_API UHydroponicsShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentResolved(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	/** Power and water of every farm, from the incidents of now. */
	void RefreshConditions();

	TWeakObjectPtr<UIncidentManager> Incidents;
	TWeakObjectPtr<UHydroponicsSubsystem> Farms;
	/** Incidents that already did their damage (Triggered comes again at each escalation). */
	TSet<FGuid> DamageDone;
};
