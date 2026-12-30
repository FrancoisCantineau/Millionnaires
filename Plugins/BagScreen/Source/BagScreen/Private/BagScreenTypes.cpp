#include "BagScreenTypes.h"

#include "InventoryComponent.h"
#include "ItemDefinition.h"

bool FBagEntry::IsSameAs(const FBagEntry& Other) const
{
	return Inventory == Other.Inventory && SlotIndex == Other.SlotIndex && Item == Other.Item && Thing == Other.Thing;
}

bool FBagEntry::IsStillThere() const
{
	if (SlotIndex == INDEX_NONE)
	{
		return Thing.IsValid();
	}
	const UInventoryComponent* Bag = Inventory.Get();
	if (!Bag || !Bag->IsValidSlotIndex(SlotIndex))
	{
		return false;
	}
	const FInventorySlot Slot = Bag->GetSlot(SlotIndex);
	return !Slot.IsEmpty() && Slot.ItemDef == Item.Get();
}

const FBagAction* FBagEntry::FindAction(FName Id) const
{
	return Actions.FindByPredicate([Id](const FBagAction& Action) { return Action.Id == Id; });
}
