#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProvisionsZoneBridge.generated.h"

class UProvisionsSubsystem;
class UZoneResourceSubsystem;

/**
 * PROJECT GLUE between Provisions and ZoneResources: what waits in the zones goes bad too, slowly in cold
 * stores that have power, faster elsewhere. What it becomes stays there: spoiled rations to find, compost for a farm.
 * Disable this plugin: the stocks of the zones keep for ever.
 */
UCLASS()
class PROVISIONSZONEBRIDGE_API UProvisionsZoneBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleSpoilStep(float Days);

	TWeakObjectPtr<UProvisionsSubsystem> Provisions;
	TWeakObjectPtr<UZoneResourceSubsystem> Zones;
	FDelegateHandle SpoilHandle;
};
