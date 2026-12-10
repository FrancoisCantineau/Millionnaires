#include "InventoryAmmoSourceComponent.h"

#include "AmmoItemFragment.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"

namespace InventoryWeapons
{
	static bool IsAmmoOfType(const UItemDefinition* Item, const FGameplayTag& AmmoType)
	{
		const UAmmoItemFragment* Ammo = Item ? Item->FindFragment<UAmmoItemFragment>() : nullptr;
		return Ammo && Ammo->AmmoType.IsValid() && Ammo->AmmoType.MatchesTag(AmmoType);
	}
}

UInventoryAmmoSourceComponent::UInventoryAmmoSourceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TArray<UInventoryComponent*> UInventoryAmmoSourceComponent::GetInventories() const
{
	return UInventoryFunctionLibrary::GetActorInventories(GetOwner());
}

int32 UInventoryAmmoSourceComponent::CountAmmo_Implementation(FGameplayTag AmmoType) const
{
	int32 Total = 0;
	for (const UInventoryComponent* Inventory : GetInventories())
	{
		if (!Inventory)
		{
			continue;
		}
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (InventoryWeapons::IsAmmoOfType(Slot.ItemDef, AmmoType))
			{
				Total += Slot.Quantity;
			}
		}
	}
	return Total;
}

int32 UInventoryAmmoSourceComponent::TakeAmmo_Implementation(FGameplayTag AmmoType, int32 Wanted)
{
	int32 Taken = 0;
	for (UInventoryComponent* Inventory : GetInventories())
	{
		if (!Inventory || Taken >= Wanted)
		{
			continue;
		}

		// Collect the ammo kinds first: RemoveItem changes the slots.
		TArray<UItemDefinition*> AmmoItems;
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (Slot.Quantity > 0 && InventoryWeapons::IsAmmoOfType(Slot.ItemDef, AmmoType))
			{
				AmmoItems.AddUnique(Slot.ItemDef.Get());
			}
		}
		for (UItemDefinition* Item : AmmoItems)
		{
			if (Taken >= Wanted)
			{
				break;
			}
			Taken += Inventory->RemoveItem(Item, Wanted - Taken);
		}
	}
	return Taken;
}
