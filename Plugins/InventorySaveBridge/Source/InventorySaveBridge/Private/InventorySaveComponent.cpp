#include "InventorySaveComponent.h"

#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "ItemDefinition.h"
#include "StructUtils/InstancedStruct.h"

void FSavedInventory::ReadFrom(const UInventoryComponent& Inventory)
{
	Slots.Reset();
	for (const FInventorySlot& Slot : Inventory.GetSlots())
	{
		FSavedInventorySlot& SavedSlot = Slots.AddDefaulted_GetRef();
		if (!Slot.IsEmpty())
		{
			SavedSlot.Item = Slot.ItemDef.Get();
			SavedSlot.Quantity = Slot.Quantity;
		}
	}
}

void FSavedInventory::WriteTo(UInventoryComponent& Inventory) const
{
	FInventorySaveData Contents;
	for (const FSavedInventorySlot& SavedSlot : Slots)
	{
		FInventorySlot& Slot = Contents.Slots.AddDefaulted_GetRef();
		if (UItemDefinition* Item = SavedSlot.Quantity > 0 ? SavedSlot.Item.LoadSynchronous() : nullptr)
		{
			Slot.ItemDef = Item;
			Slot.Quantity = SavedSlot.Quantity;
		}
	}
	Inventory.RestoreSaveData(Contents);
}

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
		Data.Inventories.Add(Inventory->GetFName()).ReadFrom(*Inventory);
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
		if (const FSavedInventory* Saved = Data->Inventories.Find(Inventory->GetFName()))
		{
			Saved->WriteTo(*Inventory);
		}
	}
}
