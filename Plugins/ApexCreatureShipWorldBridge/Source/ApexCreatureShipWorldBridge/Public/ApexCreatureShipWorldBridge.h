#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Core/ISaveable.h"
#include "Map/Events/IncidentManager.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureShipWorldBridge.generated.h"

class UApexCreatureSubsystem;

USTRUCT()
struct APEXCREATURESHIPWORLDBRIDGE_API FApexBlackoutSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Visit = -1;

	UPROPERTY()
	int32 Blackouts = 0;
};

/**
 * The ship's current <-> apex creature (level loaded or not):
 *  - while an incident cuts the lights of a zone, that zone is closed to it: it does not enter, and
 *    starves if it is there. Cutting the power of a zone drives it out;
 *  - where it fed it may leave a power cut behind (PassingBlackoutChance when it only went through,
 *    FedBlackoutChance after a real meal; rolled for each zone it leaves), MaxBlackoutsPerVisit at most
 *    (counted in the save, record "ApexBlackouts").
 * Its effect on placed lamps: UApexCreatureLampBridge.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureShipWorldBridge.ApexCreatureShipWorldBridge].
 */
UCLASS(Config = Game)
class APEXCREATURESHIPWORLDBRIDGE_API UApexCreatureShipWorldBridge : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	UPROPERTY(Config)
	float PassingBlackoutChance = 0.15f;

	UPROPERTY(Config)
	float FedBlackoutChance = 0.8f;

	/** From this satiety on, it had a real meal. */
	UPROPERTY(Config)
	float FedSatiety = 0.5f;

	UPROPERTY(Config)
	int32 MaxBlackoutsPerVisit = 1;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	void HandleZoneDrained(const FGameplayTag& Zone);
	void RefreshDarkZones();

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UIncidentManager> Incidents;
	FDelegateHandle DrainedHandle;
	TSet<FGameplayTag> DarkZones;
	int32 BlackoutVisit = -1;
	int32 BlackoutsThisVisit = 0;
};
