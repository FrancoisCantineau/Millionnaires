#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "UpgradeDefinition.generated.h"

class UItemDefinition;
class UTexture2D;

/** A quantity of one item: a material cost, a recipe output, a salvage yield. */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradeItemAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades")
	TObjectPtr<UItemDefinition> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (ClampMin = "1"))
	int32 Count = 1;
};

/** What something costs: materials (items) and, optionally, money (paid through an extension, e.g. a shop bridge). */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradePrice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (TitleProperty = "Item"))
	TArray<FUpgradeItemAmount> Materials;

	/** Money on top of the materials. 0 = none. Needs an extension that knows money (ShopUpgradesBridge). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (ClampMin = "0"))
	int32 Currency = 0;

	/** Which money. Empty = the settings' default currency. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (EditCondition = "Currency > 0"))
	FGameplayTag CurrencyTag;

	bool IsFree() const { return Materials.IsEmpty() && Currency <= 0; }
};

/**
 * One stat change. Final value = (Base + sum of Add) * product of Multiply, over every installed rank.
 * Stats are tags (Stat.Flashlight.Range, Stat.Weapon.MagazineSize...): the bridge that applies them
 * documents which ones it reads.
 */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradeStatModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (Categories = "Stat"))
	FGameplayTag Stat;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades")
	float Add = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (ClampMin = "0"))
	float Multiply = 1.f;
};

/** One rank of an upgrade: what it costs and what it changes. Ranks are bought in order. */
USTRUCT(BlueprintType)
struct UPGRADES_API FUpgradeRank
{
	GENERATED_BODY()

	/** Shown before buying ("Battery +50%"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades")
	FUpgradePrice Price;

	/**
	 * Hours of work at the workbench after paying, on the game clock (it keeps running while you are
	 * away: in Millionnaires the ship's time, while problems grow). The rank is installed when the
	 * work is done. 0 = at once.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (ClampMin = "0"))
	float WorkHours = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades", meta = (TitleProperty = "Stat"))
	TArray<FUpgradeStatModifier> Modifiers;

	/** Abilities this rank unlocks, read by bridges or Blueprints (UUpgradeSubsystem::HasGrantedTag). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upgrades")
	FGameplayTagContainer GrantedTags;
};

/**
 * An upgrade: a short tree of ranks for one piece of gear ("Flashlight battery", "Pistol magazine").
 * Author one asset per upgrade; they are found automatically (Project Settings > Game > Upgrades).
 * Upgrades belong to the player's side (the ship's workshop), not to one character: whoever picks up
 * the gear benefits from them, which suits games where you change characters (or runs).
 */
UCLASS(BlueprintType)
class UPGRADES_API UUpgradeDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Unique id, saved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade", meta = (Categories = "Upgrade"))
	FGameplayTag UpgradeId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/** Group in the workbench screen (Upgrade.Group.Flashlight, Upgrade.Group.Weapons...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	FGameplayTag Group;

	/** Order inside its group (lower first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	int32 SortOrder = 0;

	/**
	 * Gear this upgrade is for, as the data asset that identifies it (a weapon's data asset, an item...).
	 * Empty = every piece of gear that reads these stats (all flashlights, all weapons).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	TArray<TSoftObjectPtr<UObject>> Subjects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	TArray<FUpgradeRank> Ranks;

	/** Other upgrades that must be installed first (at least rank 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requirements", meta = (Categories = "Upgrade"))
	FGameplayTagContainer RequiredUpgrades;

	/** The station must have all these tags (Upgrade.Station.Workbench, a weapons bench...). Empty = any station. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requirements")
	FGameplayTagContainer RequiredStations;

	/** If set, the upgrade stays hidden until this schematic is learned (a plan found in a locker...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requirements", meta = (Categories = "Schematic,Knowledge"))
	FGameplayTag Schematic;

	UFUNCTION(BlueprintPure, Category = "Upgrade")
	int32 GetMaxRank() const { return Ranks.Num(); }

	/** True if Subject is one of Subjects, or if Subjects is empty. */
	UFUNCTION(BlueprintPure, Category = "Upgrade")
	bool AppliesTo(const UObject* Subject) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};

/**
 * A crafting recipe at a workbench: materials in, items out (ammo, batteries, bandages...).
 * Action lets a bridge do something instead of (or on top of) giving items: repair the weapon in
 * hand, refill the flashlight... (published as an extra tag of Event.Upgrade.Crafted and passed to
 * every extension).
 */
UCLASS(BlueprintType)
class UPGRADES_API UCraftRecipe : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe", meta = (Categories = "Recipe"))
	FGameplayTag RecipeId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FGameplayTag Group;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	int32 SortOrder = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FUpgradePrice Price;

	/** Given to the crafter (what does not fit stays at the workbench, see AUpgradeWorkbench::Storage). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe", meta = (TitleProperty = "Item"))
	TArray<FUpgradeItemAmount> Outputs;

	/** Something a bridge does when crafted (Upgrade.Action.RepairWeapon...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FGameplayTag Action;

	/** Free number for the action (durability repaired, charge added...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	float ActionMagnitude = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requirements", meta = (Categories = "Upgrade"))
	FGameplayTagContainer RequiredUpgrades;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requirements")
	FGameplayTagContainer RequiredStations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requirements", meta = (Categories = "Schematic,Knowledge"))
	FGameplayTag Schematic;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
