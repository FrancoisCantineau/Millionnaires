#include "ConsumableItemLibrary.h"

#include "Consumable/ConsumableConfig.h"
#include "Consumable/ConsumableEffect.h"
#include "ConsumableItemFragment.h"
#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "InventoryConsumablesModule.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"

namespace InventoryConsumables
{
	static const UConsumableConfig* GetConfig(const UItemDefinition* Item)
	{
		const UConsumableItemFragment* Fragment = Item ? Item->FindFragment<UConsumableItemFragment>() : nullptr;
		return Fragment ? Fragment->Config.Get() : nullptr;
	}
}

bool UConsumableItemLibrary::IsConsumable(const UItemDefinition* Item)
{
	const UConsumableConfig* Config = InventoryConsumables::GetConfig(Item);
	return Config && Config->Effects.Num() > 0;
}

bool UConsumableItemLibrary::CanUseItem(const UItemDefinition* Item, AActor* User)
{
	const UConsumableConfig* Config = InventoryConsumables::GetConfig(Item);
	if (!Config || !User)
	{
		return false;
	}

	const FConsumableContext Context(User);
	for (const UConsumableEffect* Effect : Config->Effects)
	{
		if (Effect && Effect->CanApplyEffect(Context))
		{
			return true;
		}
	}
	return false;
}

EConsumableResult UConsumableItemLibrary::UseItemInSlot(UInventoryComponent* Inventory, int32 SlotIndex, AActor* User)
{
	if (!User)
	{
		return EConsumableResult::Failed_NoTarget;
	}
	if (!Inventory || !Inventory->IsValidSlotIndex(SlotIndex))
	{
		return EConsumableResult::Failed_InvalidItem;
	}

	const FInventorySlot Slot = Inventory->GetSlot(SlotIndex);
	const UConsumableConfig* Config = InventoryConsumables::GetConfig(Slot.ItemDef);
	if (Slot.IsEmpty() || !Config || Config->Effects.Num() == 0)
	{
		return EConsumableResult::Failed_InvalidItem;
	}

	const FConsumableContext Context(User);
	bool bAnyApplied = false;
	bool bAllFull = true;
	for (UConsumableEffect* Effect : Config->Effects)
	{
		if (!Effect || !Effect->CanApplyEffect(Context))
		{
			continue;
		}

		const EConsumableResult Result = Effect->ApplyEffect(Context);
		bAnyApplied |= Result == EConsumableResult::Success;
		bAllFull &= Result == EConsumableResult::Failed_AlreadyFull;
	}

	if (!bAnyApplied)
	{
		return bAllFull ? EConsumableResult::Failed_AlreadyFull : EConsumableResult::Failed_CannotConsume;
	}

	if (Config->bConsumeOnUse)
	{
		Inventory->RemoveOneFromSlot(SlotIndex);
	}

	UE_LOG(LogInventoryConsumables, Verbose, TEXT("%s used %s"), *User->GetName(), *GetNameSafe(Slot.ItemDef));
	return EConsumableResult::Success;
}

EConsumableResult UConsumableItemLibrary::UseFirstItemWithEffectTag(AActor* User, FGameplayTag EffectTag)
{
	if (!User)
	{
		return EConsumableResult::Failed_NoTarget;
	}

	EConsumableResult LastFailure = EConsumableResult::Failed_InvalidItem;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(User))
	{
		const TArray<FInventorySlot>& Slots = Inventory->GetSlots();
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const UConsumableConfig* Config = InventoryConsumables::GetConfig(Slots[Index].ItemDef);
			if (Slots[Index].IsEmpty() || !Config || (EffectTag.IsValid() && !Config->GetEffectTags().HasTag(EffectTag)))
			{
				continue;
			}

			const EConsumableResult Result = UseItemInSlot(Inventory, Index, User);
			if (Result == EConsumableResult::Success)
			{
				return Result;
			}
			LastFailure = Result;
		}
	}
	return LastFailure;
}
