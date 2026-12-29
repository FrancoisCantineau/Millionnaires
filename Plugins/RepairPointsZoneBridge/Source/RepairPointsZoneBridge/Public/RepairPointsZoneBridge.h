#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "RepairPointsZoneBridge.generated.h"

class UMissionDefinition;

/**
 * PROJECT GLUE between RepairPoints, ShipMission and ZoneResources: for each mission on the dashboard,
 * where the parts of its repairs can still be found. The nearest known zones first; the ones already
 * emptied are named too, so the player sees that he has to go further.
 * Disable this plugin: the dashboard says what to bring, not where to look.
 */
UCLASS()
class REPAIRPOINTSZONEBRIDGE_API URepairPointsZoneBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Seconds between two updates of the notes. */
	float RefreshSeconds = 3.f;

	/** Zones with some left that are named, per part. */
	int32 MaxZones = 2;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();
	/** "Scrap, wire: Workshop (empty), Substation B". */
	FText DescribeSources(const FGameplayTag& Resource, const TArray<FText>& PartNames) const;

	/** Missions with a note of ours. */
	TSet<TWeakObjectPtr<UMissionDefinition>> Noted;
	FTimerHandle RefreshTimer;
};
