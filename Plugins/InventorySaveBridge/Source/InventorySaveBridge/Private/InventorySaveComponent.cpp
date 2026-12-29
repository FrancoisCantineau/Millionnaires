#include "InventorySaveComponent.h"

#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "ItemDefinition.h"
#include "StructUtils/InstancedStruct.h"

UInventorySaveComponent::UInventorySaveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FInstancedStruct UInventorySaveComponent::CaptureState_Implementation() const
{
	FInventoriesSaveData Data;
	TInlineComponentArray<UInventoryComponent*> Inventories(GetOwner());
	for (const UInventoryComponent* Inventory : Inventories)
	{
		FSavedInventory& Saved = Data.Inventories.Add(Inventory->GetFName());
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			FSavedInventorySlot& SavedSlot = Saved.Slots.AddDefaulted_GetRef();
			if (!Slot.IsEmpty())
			{
				SavedSlot.Item = Slot.ItemDef.Get();
				SavedSlot.Quantity = Slot.Quantity;
			}
		}
	}
	return FInstancedStruct::Make(Data);
}

void UInventorySaveComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FInventoriesSaveData* Data = InState.GetPtr<FInventoriesSaveData>();
	if (!Data)
	{
		return;
	}
	TInlineComponentArray<UInventoryComponent*> Inventories(GetOwner());
	for (UInventoryComponent* Inventory : Inventories)
	{
		const FSavedInventory* Saved = Data->Inventories.Find(Inventory->GetFName());
		if (!Saved)
		{
			continue;
		}
		FInventorySaveData Contents;
		for (const FSavedInventorySlot& SavedSlot : Saved->Slots)
		{
			FInventorySlot& Slot = Contents.Slots.AddDefaulted_GetRef();
			if (UItemDefinition* Item = SavedSlot.Quantity > 0 ? SavedSlot.Item.LoadSynchronous() : nullptr)
			{
				Slot.ItemDef = Item;
				Slot.Quantity = SavedSlot.Quantity;
			}
		}
		Inventory->RestoreSaveData(Contents);
	}
}
