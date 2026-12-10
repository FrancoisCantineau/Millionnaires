#include "WalletLibrary.h"

#include "CurrencyItemFragment.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "ShopTags.h"

namespace
{
	FGameplayTag ResolveCurrency(const FGameplayTag& CurrencyTag)
	{
		return CurrencyTag.IsValid() ? CurrencyTag : ShopTags::Currency_Credits;
	}
}

int32 UWalletLibrary::GetUnitValue(const UItemDefinition* Item, FGameplayTag CurrencyTag)
{
	const UCurrencyItemFragment* Currency = Item ? Item->FindFragment<UCurrencyItemFragment>() : nullptr;
	return (Currency && Currency->CurrencyTag.MatchesTagExact(ResolveCurrency(CurrencyTag))) ? Currency->ValuePerUnit : 0;
}

int32 UWalletLibrary::GetBalance(const AActor* Actor, FGameplayTag CurrencyTag)
{
	int32 Balance = 0;
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty())
			{
				Balance += GetUnitValue(Slot.ItemDef, CurrencyTag) * Slot.Quantity;
			}
		}
	}
	return Balance;
}

bool UWalletLibrary::CanAfford(const AActor* Actor, int32 Amount, FGameplayTag CurrencyTag)
{
	return Amount <= 0 || GetBalance(Actor, CurrencyTag) >= Amount;
}

bool UWalletLibrary::Spend(AActor* Actor, int32 Amount, FGameplayTag CurrencyTag, UItemDefinition* ChangeItem)
{
	if (Amount <= 0)
	{
		return true;
	}
	if (!CanAfford(Actor, Amount, CurrencyTag))
	{
		return false;
	}

	// Money kinds held, smallest unit first.
	struct FHeld
	{
		UItemDefinition* Item = nullptr;
		int32 Value = 0;
	};
	TArray<FHeld> Kinds;
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			const int32 Value = Slot.IsEmpty() ? 0 : GetUnitValue(Slot.ItemDef, CurrencyTag);
			if (Value > 0 && !Kinds.ContainsByPredicate([&Slot](const FHeld& Held) { return Held.Item == Slot.ItemDef; }))
			{
				Kinds.Add({ Slot.ItemDef, Value });
			}
		}
	}
	Kinds.Sort([](const FHeld& A, const FHeld& B) { return A.Value < B.Value; });

	int32 Paid = 0;
	for (const FHeld& Kind : Kinds)
	{
		while (Paid < Amount)
		{
			bool bRemoved = false;
			for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
			{
				if (Inventory->RemoveItem(Kind.Item, 1) > 0)
				{
					bRemoved = true;
					break;
				}
			}
			if (!bRemoved)
			{
				break; // this kind is exhausted
			}
			Paid += Kind.Value;
		}
		if (Paid >= Amount)
		{
			break;
		}
	}

	if (Paid > Amount && ChangeItem)
	{
		Give(Actor, Paid - Amount, ChangeItem);
	}
	return Paid >= Amount;
}

int32 UWalletLibrary::Give(AActor* Actor, int32 Amount, UItemDefinition* CurrencyItem)
{
	const UCurrencyItemFragment* Currency = CurrencyItem ? CurrencyItem->FindFragment<UCurrencyItemFragment>() : nullptr;
	if (!Actor || !Currency || Amount <= 0)
	{
		return 0;
	}
	const int32 Units = Amount / FMath::Max(1, Currency->ValuePerUnit);
	const int32 Added = UInventoryFunctionLibrary::AddItemToActor(Actor, CurrencyItem, Units);
	return Added * Currency->ValuePerUnit;
}
