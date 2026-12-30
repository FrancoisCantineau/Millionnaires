#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HydroponicsZoneBridge.generated.h"

class UHydroponicsSubsystem;
class UZoneResourceSubsystem;

/**
 * PROJECT GLUE between Hydroponics and ZoneResources: ripe crops are part of the stock of their zone.
 *  - a bed that ripens adds its units to the stock, one that is picked or withers removes them;
 *  - food taken from the stock by somebody else (the crew, spoiling) empties beds once what was
 *    lying around is gone, so that nothing is eaten twice;
 *  - the stock no longer grows back by itself in a farm zone: the beds do it.
 * Disable this plugin: the stock of the zone grows back by itself again, whatever the farm does.
 */
UCLASS()
class HYDROPONICSZONEBRIDGE_API UHydroponicsZoneBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleRipeUnits(FGameplayTag Zone, FGameplayTag Produce, float Delta, bool bTakenOutside);

	UFUNCTION()
	void HandleStockChanged(FGameplayTag Zone, FGameplayTag Resource, float NewAmount, float Delta);

	void SetNaturalRegen(bool bOn) const;

	TWeakObjectPtr<UHydroponicsSubsystem> Farms;
	TWeakObjectPtr<UZoneResourceSubsystem> Zones;
	FDelegateHandle RipeHandle;
	/** This bridge is changing the stock. */
	bool bMovingStock = false;
};
