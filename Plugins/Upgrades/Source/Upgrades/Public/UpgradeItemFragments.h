#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "UpgradeDefinition.h"
#include "UpgradeItemFragments.generated.h"

/**
 * Makes an item a material. Optional: any item can be a cost. This fragment tells stock extensions
 * (DispatchUpgradesBridge) which shared stock the material comes from, so a workbench can use
 * parts brought back by the crew: one "Scrap metal" = 1 unit of Resource.Parts.
 */
UCLASS(meta = (DisplayName = "Upgrade Material"))
class UPGRADES_API UUpgradeMaterialFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	/** Stock this material can be drawn from (Resource.Parts...). Empty = only real items count.
	 *  Give each stock resource to ONE material only: two materials on the same stock would both count it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Material")
	FGameplayTag StockResource;

	/** Stock units one item is worth. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Material", meta = (ClampMin = "0.01"))
	float StockUnitsPerItem = 1.f;
};

/** The item can be taken apart at a workbench: a broken pistol gives springs and scrap. */
UCLASS(meta = (DisplayName = "Salvage"))
class UPGRADES_API UUpgradeSalvageFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salvage", meta = (TitleProperty = "Item"))
	TArray<FUpgradeItemAmount> Yield;
};

/** Reading this item teaches schematics (a plan in a toolbox). Used, or salvaged, at a workbench. */
UCLASS(meta = (DisplayName = "Schematic"))
class UPGRADES_API UUpgradeSchematicFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Schematic", meta = (Categories = "Schematic,Knowledge"))
	FGameplayTagContainer Schematics;

	/** Removed from the inventory once learned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Schematic")
	bool bConsumeWhenLearned = true;
};
