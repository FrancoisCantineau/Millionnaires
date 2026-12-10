#include "ShopUpgradeExtension.h"

#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "WalletLibrary.h"

bool UShopUpgradeExtension::GetCurrencyBalance(const AActor* Payer, FGameplayTag Currency, int32& OutBalance) const
{
	OutBalance = UWalletLibrary::GetBalance(Payer, Currency);
	return true;
}

bool UShopUpgradeExtension::SpendCurrency(AActor* Payer, FGameplayTag Currency, int32 Amount)
{
	// Change comes back in the smallest money the payer holds.
	UItemDefinition* Smallest = nullptr;
	int32 SmallestValue = MAX_int32;
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Payer))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			const int32 Value = Slot.IsEmpty() ? 0 : UWalletLibrary::GetUnitValue(Slot.ItemDef, Currency);
			if (Value > 0 && Value < SmallestValue)
			{
				Smallest = Slot.ItemDef;
				SmallestValue = Value;
			}
		}
	}
	return UWalletLibrary::Spend(Payer, Amount, Currency, Smallest);
}
