#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "RepairPointsSettings.generated.h"

class URepairRecipe;

/** Project Settings > Game > Repair Points. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Repair Points"))
class REPAIRPOINTS_API URepairPointsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** The repairs of the game. A point placed in a level finds its own by its Repair Tag. */
	UPROPERTY(Config, EditAnywhere, Category = "Repairs")
	TArray<TSoftObjectPtr<URepairRecipe>> Recipes;
};
