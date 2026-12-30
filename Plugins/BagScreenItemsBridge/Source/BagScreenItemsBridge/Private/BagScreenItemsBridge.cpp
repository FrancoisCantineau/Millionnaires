#include "BagScreenItemsBridge.h"

#include "BagScreenSubsystem.h"
#include "Engine/World.h"
#include "InventoryComponent.h"
#include "ItemActor.h"
#include "ItemDefinition.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "BagScreenItemsBridge"

namespace BagScreenItemsPrivate
{
	constexpr int32 DropOrder = 100;

	static FText Drop(AActor* User, UInventoryComponent* Inventory, int32 SlotIndex, bool bAll)
	{
		const FInventorySlot Slot = Inventory ? Inventory->GetSlot(SlotIndex) : FInventorySlot();
		if (!User || Slot.IsEmpty())
		{
			return FText::GetEmpty();
		}
		const int32 Amount = bAll ? Slot.Quantity : 1;
		// On the floor before it leaves the bag: a drop that fails must not lose anything.
		if (!AItemActor::DropInFrontOf(User, Slot.ItemDef, Amount))
		{
			return GameText::Get(TEXT("Bag.Drop.Failed"), LOCTEXT("Failed", "Not here."));
		}
		if (bAll)
		{
			Inventory->ClearSlot(SlotIndex);
		}
		else
		{
			Inventory->RemoveOneFromSlot(SlotIndex);
		}
		return FText::Format(GameText::Get(TEXT("Bag.Drop.Done"), LOCTEXT("Done", "On the floor: {0}")), Slot.ItemDef->DisplayName);
	}

	static void AddAction(AActor& User, FBagEntry& Entry, FName Id, const FText& Label, int32 Order, bool bAll)
	{
		FBagAction& Action = Entry.Actions.AddDefaulted_GetRef();
		Action.Id = Id;
		Action.Label = Label;
		Action.Order = Order;
		Action.Run = [WeakUser = TWeakObjectPtr<AActor>(&User), Inventory = Entry.Inventory, Slot = Entry.SlotIndex, bAll]()
		{
			return Drop(WeakUser.Get(), Inventory.Get(), Slot, bAll);
		};
	}
}

bool UBagScreenItemsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBagScreenItemsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(&InWorld))
	{
		Bag->OnDescribe.AddUObject(this, &UBagScreenItemsBridge::Describe);
	}
}

void UBagScreenItemsBridge::Describe(AActor& User, FBagEntry& Entry)
{
	using namespace BagScreenItemsPrivate;
	if (!Entry.Inventory.IsValid() || !Entry.Item.IsValid())
	{
		return;
	}
	const bool bPile = Entry.Quantity > 1;
	AddAction(User, Entry, TEXT("Drop"), bPile ? GameText::Get(TEXT("Bag.Drop.One"), LOCTEXT("DropOne", "Put one down"))
		: GameText::Get(TEXT("Bag.Drop"), LOCTEXT("Drop", "Put down")), DropOrder, false);
	if (bPile)
	{
		AddAction(User, Entry, TEXT("DropAll"), GameText::Get(TEXT("Bag.Drop.All"), LOCTEXT("DropAll", "Put them all down")), DropOrder + 1, true);
	}
}

#undef LOCTEXT_NAMESPACE
