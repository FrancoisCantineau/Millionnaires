#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InventoryFunctionLibrary.generated.h"

class AActor;
class UInventoryComponent;
class UItemDefinition;

/** Blueprint helpers around inventories: find the inventory of an actor, count, add, remove and move items. */
UCLASS()
class INVENTORYSYSTEM_API UInventoryFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Moves up to Quantity units of Item from Source to Destination — e.g. player inventory to
	 *  a locker, or back. Only moves what Destination can take; the rest stays in Source, items are
	 *  never lost. Returns how many units were actually moved. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static int32 TransferItem(UInventoryComponent* Source, UInventoryComponent* Destination, UItemDefinition* Item, int32 Quantity);

	/** Every inventory component on Actor, specialized pockets first (see
	 *  URestrictedInventoryComponent::IsSpecialized), then the general ones. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static TArray<UInventoryComponent*> GetActorInventories(const AActor* Actor);

	/** Gives Item to an actor that may carry several inventories (pockets for weapons, consumables,
	 *  a general bag...): fills the specialized pockets that accept it first, then the others.
	 *  Returns how many units were added (can be less than Quantity when everything is full). */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static int32 AddItemToActor(AActor* Actor, UItemDefinition* Item, int32 Quantity = 1);

	/** How many units of Item the actor's inventories could still take, all together. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	static int32 GetActorRoomForItem(const AActor* Actor, const UItemDefinition* Item);

	/** Total units of Item across all the actor's inventories. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	static int32 GetActorItemCount(const AActor* Actor, const UItemDefinition* Item);
};
