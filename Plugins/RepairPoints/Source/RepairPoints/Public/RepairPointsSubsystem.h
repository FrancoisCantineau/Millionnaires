#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RepairPointsSubsystem.generated.h"

class URepairPointComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnRepairPointRegistered, URepairPointComponent*);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnRepairPointRepaired, URepairPointComponent*, AActor*);

/**
 * The repair points of the level, for bridges: which ones exist, when one appears (level streamed
 * in), when one is repaired. Console: repair.list, repair.finish <number>.
 */
UCLASS()
class REPAIRPOINTS_API URepairPointsSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static URepairPointsSubsystem* Get(const UObject* WorldContextObject);

	void RegisterPoint(URepairPointComponent* Point);
	void UnregisterPoint(URepairPointComponent* Point);

	UFUNCTION(BlueprintPure, Category = "Repair")
	TArray<URepairPointComponent*> GetPoints() const;

	FOnRepairPointRegistered OnPointRegistered;

	/** Repaired (after the point's own OnRepaired). The worker may be null. */
	FOnRepairPointRepaired OnPointRepaired;

private:
	TArray<TWeakObjectPtr<URepairPointComponent>> Points;
};
