#pragma once

#include "CoreMinimal.h"
#include "Consumable/ConsumableInterface.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ConsumableItemLibrary.generated.h"

class AActor;
class UInventoryComponent;
class UItemDefinition;

/** Uses consumable items from inventories: is it consumable, can it be used, use the item in a slot or the first item with an effect tag. */
UCLASS()
class INVENTORYCONSUMABLES_API UConsumableItemLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** True if Item has a Consumable fragment with at least one effect. */
	UFUNCTION(BlueprintPure, Category = "Inventory|Consumables")
	static bool IsConsumable(const UItemDefinition* Item);

	/** True if using Item on User would do something (at least one effect applies). */
	UFUNCTION(BlueprintPure, Category = "Inventory|Consumables")
	static bool CanUseItem(const UItemDefinition* Item, AActor* User);

	/** Uses the item in SlotIndex of Inventory on User: applies every effect that can apply and,
	 *  if at least one did and the config says so, removes one unit from the slot. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Consumables")
	static EConsumableResult UseItemInSlot(UInventoryComponent* Inventory, int32 SlotIndex, AActor* User);

	/** Uses the first item in User's inventories whose effects carry EffectTag (for example
	 *  Consumable.Health for a "quick heal" key). Returns Failed_InvalidItem if none is found. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Consumables")
	static EConsumableResult UseFirstItemWithEffectTag(AActor* User, FGameplayTag EffectTag);
};
