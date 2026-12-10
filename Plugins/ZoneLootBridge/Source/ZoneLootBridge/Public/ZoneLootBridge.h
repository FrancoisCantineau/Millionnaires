#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "LootZoneProvider.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ZoneLootBridge.generated.h"

class UItemDefinition;
class UZoneResourceSubsystem;

ZONELOOTBRIDGE_API DECLARE_LOG_CATEGORY_EXTERN(LogZoneLootBridge, Log, All);

/**
 * Item fragment: what this item is in the world's stocks. A ration pack = 1 Resource.Food.Preserved,
 * found in fridges and lockers. A container in a zone offers the item only while the zone still
 * holds that resource, and opening it takes the units from the zone (the Dispatch sees it).
 */
UCLASS(meta = (DisplayName = "Zone Loot"))
class ZONELOOTBRIDGE_API UZoneLootFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Zone units one item uses up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (ClampMin = "0.01"))
	float UnitsPerItem = 1.f;

	/** Relative chance among the zone's candidates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (ClampMin = "1"))
	int32 MinQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (ClampMin = "1"))
	int32 MaxQuantity = 1;

	/** Containers it can be in (Container.Fridge, Container.Locker...). Empty = any container. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (Categories = "Container"))
	FGameplayTagContainer ContainerTags;

	/** Only in zones with all these traits (Zone.Trait.Luxury for jewels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone Loot", meta = (Categories = "Zone.Trait"))
	FGameplayTagContainer RequiredZoneTraits;
};

/** Project Settings > Game > Zone Loot. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Zone Loot"))
class ZONELOOTBRIDGE_API UZoneLootSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Finds every item asset with a Zone Loot fragment at startup. */
	UPROPERTY(Config, EditAnywhere, Category = "Items")
	bool bAutoDiscoverItems = true;

	/** Limit discovery to these folders (empty = whole project). */
	UPROPERTY(Config, EditAnywhere, Category = "Items", meta = (ContentDir, EditCondition = "bAutoDiscoverItems"))
	TArray<FDirectoryPath> DiscoveryPaths;

	/** Always in the catalog (even with discovery off). */
	UPROPERTY(Config, EditAnywhere, Category = "Items")
	TArray<TSoftObjectPtr<UItemDefinition>> Items;

	/** A half-empty zone offers its resource half as often (down to MinWeightScale). */
	UPROPERTY(Config, EditAnywhere, Category = "Distribution")
	bool bScaleWeightWithStock = true;

	UPROPERTY(Config, EditAnywhere, Category = "Distribution", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "bScaleWeightWithStock"))
	float MinWeightScale = 0.15f;

	/** Priority of this provider in the loot system (highest wins). */
	UPROPERTY(Config, EditAnywhere, Category = "Distribution")
	int32 ProviderPriority = 10;
};

/**
 * The loot system's zone provider, backed by ZoneResources. Registers itself when the game starts.
 * Containers without a zone ask ResolveZone (zone volumes); a zone with no matching item for
 * the container lets the container use its own table; a zone emptied by looting or by Dispatch
 * teams gives empty containers.
 */
UCLASS()
class ZONELOOTBRIDGE_API UZoneLootProviderSubsystem : public UGameInstanceSubsystem, public ILootZoneProvider
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ ILootZoneProvider
	virtual FGameplayTag ResolveZone_Implementation(const FLootQuery& Query) override;
	virtual bool GetLootCandidates_Implementation(const FLootQuery& Query, TArray<FLootCandidate>& OutCandidates) override;
	virtual int32 ReserveLoot_Implementation(const FLootQuery& Query, UItemDefinition* Item, int32 Quantity) override;

	/** Adds an item to the catalog at runtime (DLC, generated items). */
	UFUNCTION(BlueprintCallable, Category = "Zone Loot")
	void AddCatalogItem(UItemDefinition* Item);

	UFUNCTION(BlueprintPure, Category = "Zone Loot")
	TArray<UItemDefinition*> GetCatalog() const;

private:
	void BuildCatalog();
	UZoneResourceSubsystem* GetZones() const;
	FGameplayTag ZoneOf(const FLootQuery& Query) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UItemDefinition>> Catalog;
};
