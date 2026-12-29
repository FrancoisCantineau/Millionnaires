#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HydroponicsInventoryBridge.generated.h"

class AActor;
class UHydroponicsSubsystem;
class UInventoryComponent;
class UItemDefinition;

/** The item a crop becomes in a bag. */
USTRUCT(BlueprintType)
struct HYDROPONICSINVENTORYBRIDGE_API FHydroProduceItem
{
	GENERATED_BODY()

	/** What the crop gives (child tags too). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	FGameplayTag Produce;

	/** One of these per unit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TSoftObjectPtr<UItemDefinition> Item;
};

/** An item that feeds crops. */
USTRUCT(BlueprintType)
struct HYDROPONICSINVENTORYBRIDGE_API FHydroCompostItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TSoftObjectPtr<UItemDefinition> Item;

	/** Compost units one of them is worth. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics", meta = (ClampMin = "0.01"))
	float Compost = 1.f;
};

/** Project Settings > Game > Hydroponics: Inventory. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Hydroponics: Inventory"))
class HYDROPONICSINVENTORYBRIDGE_API UHydroponicsInventorySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Hydroponics", meta = (TitleProperty = "Produce"))
	TArray<FHydroProduceItem> ProduceItems;

	/** Used in this order. */
	UPROPERTY(Config, EditAnywhere, Category = "Hydroponics", meta = (TitleProperty = "Item"))
	TArray<FHydroCompostItem> CompostItems;
};

/**
 * PROJECT GLUE between Hydroponics and InventorySystem: what is harvested goes in the bag of the
 * harvester (as much as fits), and spoiled food carried feeds the crops.
 * Disable this plugin: harvesting empties the bed and gives nothing to carry.
 */
UCLASS()
class HYDROPONICSINVENTORYBRIDGE_API UHydroponicsInventoryBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	int32 GiveProduce(AActor* Harvester, FGameplayTag Produce, int32 Units) const;
	float CountCompost(const AActor* Worker) const;
	float TakeCompost(AActor* Worker, float MaxCompost) const;

	/** The inventories may be on the pawn or on its player state. */
	static TArray<UInventoryComponent*> GetInventories(const AActor* Worker);

	TWeakObjectPtr<UHydroponicsSubsystem> Farms;
};
