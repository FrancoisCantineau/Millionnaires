#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "RepairRecipe.generated.h"

/** Something a repair uses up. */
USTRUCT(BlueprintType)
struct REPAIRPOINTS_API FRepairPart
{
	GENERATED_BODY()

	/** The part, as whoever counts it knows it (an item definition for RepairPointsInventoryBridge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TSoftObjectPtr<UPrimaryDataAsset> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Shown on the prompt and the dashboard ("Energy cell"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FText Name;

	/** Kind of stock it comes from (Resource.Power...): lets a bridge say where to look. Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FGameplayTag Resource;
};

/**
 * How a repair goes, as data: how long, how loud, which parts, whether it can be patched up without
 * them, whether it slips back. One asset per kind of repair. List it in Project Settings > Repair
 * Points: a point placed in a level with the same Repair Tag follows it, nothing else to fill in.
 * Right click > Miscellaneous > Data Asset > RepairRecipe.
 */
UCLASS(BlueprintType)
class REPAIRPOINTS_API URepairRecipe : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Points with this tag follow the recipe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	FGameplayTag RepairTag;

	/** Prompt ("Close the gas valve"). A prompt written on the point wins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	FText Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Work", meta = (ClampMin = "0.1", Units = "s"))
	float RepairSeconds = 20.f;

	/** How loud the work is for the AI (0 = silent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Work", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.8f;

	/** Used up when the work ends. Empty = bare hands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Parts", meta = (TitleProperty = "Name"))
	TArray<FRepairPart> Parts;

	/** Without the parts, it can still be patched up: longer, and Event.Repair.Makeshift says it will
	 *  not last. Off = no parts, no repair. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Parts")
	bool bMakeshiftAllowed = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Parts", meta = (ClampMin = "1.0", EditCondition = "bMakeshiftAllowed"))
	float MakeshiftTimeFactor = 2.f;

	/** Broken points with the same group only count once all of them hold at the same time (three valves
	 *  against the pressure). Each holds HoldSeconds after its own work, then slips back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Hold")
	FGameplayTag HoldGroup;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Hold", meta = (ClampMin = "0.0", Units = "s"))
	float HoldSeconds = 0.f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("RepairRecipe"), GetFName());
	}
};
