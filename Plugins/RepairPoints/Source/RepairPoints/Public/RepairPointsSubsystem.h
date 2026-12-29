#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "RepairPointsSubsystem.generated.h"

class UPrimaryDataAsset;
class URepairPointComponent;
class URepairRecipe;
struct FRepairPart;

/** How many of a part this worker has. */
DECLARE_DELEGATE_RetVal_TwoParams(int32, FCountRepairParts, const AActor* /*Worker*/, UPrimaryDataAsset* /*Item*/);
/** Takes that many from the worker. False (and nothing taken) if there are not enough. */
DECLARE_DELEGATE_RetVal_ThreeParams(bool, FTakeRepairParts, AActor* /*Worker*/, UPrimaryDataAsset* /*Item*/, int32 /*Count*/);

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

	/** The recipe of Project Settings > Repair Points with this tag, or null. */
	UFUNCTION(BlueprintPure, Category = "Repair")
	URepairRecipe* FindRecipe(FGameplayTag RepairTag) const;

	/** Set by whoever knows what the worker carries (a bridge). Without it, repairs cost no part. */
	FCountRepairParts CountParts;
	FTakeRepairParts TakeParts;

	bool ArePartsCounted() const { return CountParts.IsBound() && TakeParts.IsBound(); }

	/** What the worker carries of a part (0 without a worker). Every part counts as there when nobody counts them. */
	int32 GetPartCount(const AActor* Worker, const FRepairPart& Part) const;
	bool HasParts(const AActor* Worker, const TArray<FRepairPart>& Parts) const;
	/** All of them, or nothing. */
	bool UseParts(AActor* Worker, const TArray<FRepairPart>& Parts) const;

	FOnRepairPointRegistered OnPointRegistered;

	/** Repaired (after the point's own OnRepaired). The worker may be null. */
	FOnRepairPointRepaired OnPointRepaired;

private:
	TArray<TWeakObjectPtr<URepairPointComponent>> Points;
};
