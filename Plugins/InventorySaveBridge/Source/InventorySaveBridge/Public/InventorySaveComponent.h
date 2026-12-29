#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ISaveable.h"
#include "UObject/SoftObjectPtr.h"
#include "InventorySaveComponent.generated.h"

class UInventoryComponent;
class UItemDefinition;

/** One slot, by asset path. Item null = empty slot. */
USTRUCT()
struct INVENTORYSAVEBRIDGE_API FSavedInventorySlot
{
	GENERATED_BODY()

	UPROPERTY()
	TSoftObjectPtr<UItemDefinition> Item;

	UPROPERTY()
	int32 Quantity = 0;
};

USTRUCT()
struct INVENTORYSAVEBRIDGE_API FSavedInventory
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FSavedInventorySlot> Slots;

	void ReadFrom(const UInventoryComponent& Inventory);
	void WriteTo(UInventoryComponent& Inventory) const;
};

/** Every inventory of an actor, by component name. */
USTRUCT()
struct INVENTORYSAVEBRIDGE_API FInventoriesSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, FSavedInventory> Inventories;
};

/**
 * Saves every UInventoryComponent of its owner through the owner's UPersistentActorComponent.
 * Added by itself to every persistent actor that has an inventory; adding it in Blueprint works too.
 * An item whose asset is gone comes back as an empty slot.
 */
UCLASS(ClassGroup = (Save), meta = (BlueprintSpawnableComponent, DisplayName = "Inventory Save"))
class INVENTORYSAVEBRIDGE_API UInventorySaveComponent : public UActorComponent, public ISaveable
{
	GENERATED_BODY()

public:
	UInventorySaveComponent();

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;
};
