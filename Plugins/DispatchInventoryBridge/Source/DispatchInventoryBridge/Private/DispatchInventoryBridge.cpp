#include "DispatchInventoryBridge.h"

#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Engine/GameInstance.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "InventoryTypes.h"
#include "ItemDefinition.h"

// ---------------------------------------------------------------------------------------------
// Loadout service

bool UDispatchInventoryLoadoutService::GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats)
{
	if (const UItemDefinition* ItemDef = Cast<UItemDefinition>(Item.LoadSynchronous()))
	{
		const UDispatchGearFragment* Gear = ItemDef->FindFragment<UDispatchGearFragment>();
		if (!Gear)
		{
			OutStats = FDispatchGearStats();
			return false;
		}
		OutStats = Gear->Stats;
		if (OutStats.DisplayName.IsEmpty())
		{
			OutStats.DisplayName = ItemDef->DisplayName;
		}
		return true;
	}
	return Super::GetGearStats_Implementation(Item, OutStats);
}

namespace DispatchInventoryBridgePrivate
{
	/** What Count units of Item are worth to the crew. False if they have no use for it. */
	static bool DescribeItem(const UItemDefinition* Item, int32 Count, FDispatchHaulEntry& Out)
	{
		Out = FDispatchHaulEntry();
		if (!Item || Count <= 0)
		{
			return false;
		}
		if (UDispatchInventoryLibrary::IsDispatchSupply(Item))
		{
			const UDispatchSupplyFragment* Supply = Item->FindFragment<UDispatchSupplyFragment>();
			Out.Resource = Supply->Resource;
			Out.Amount = Supply->UnitsPerItem * Count;
		}
		else if (!UDispatchInventoryLibrary::IsDispatchGear(Item))
		{
			return false;
		}
		Out.Item = TSoftObjectPtr<UObject>(const_cast<UItemDefinition*>(Item));
		Out.Count = Count;
		return true;
	}
}

void UDispatchInventoryLoadoutService::GetPlayerItems_Implementation(AActor* Player, TArray<FDispatchHaulEntry>& OutItems)
{
	OutItems.Reset();
	TArray<const UItemDefinition*> Seen;
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Player))
	{
		if (!Inventory)
		{
			continue;
		}
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			const UItemDefinition* Item = Slot.ItemDef;
			if (!Item || Slot.Quantity <= 0 || Seen.Contains(Item))
			{
				continue;
			}
			Seen.Add(Item);
			FDispatchHaulEntry Line;
			if (DispatchInventoryBridgePrivate::DescribeItem(Item, UInventoryFunctionLibrary::GetActorItemCount(Player, Item), Line))
			{
				OutItems.Add(Line);
			}
		}
	}
}

bool UDispatchInventoryLoadoutService::DepositPlayerItem_Implementation(AActor* Player, const TSoftObjectPtr<UObject>& Item, FDispatchHaulEntry& OutDeposited)
{
	OutDeposited = FDispatchHaulEntry();
	const UItemDefinition* ItemDef = Cast<UItemDefinition>(Item.LoadSynchronous());
	if (!ItemDef || !Dispatch)
	{
		return false;
	}
	int32 Moved = 0;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Player))
	{
		const int32 NumSlots = Inventory ? Inventory->GetSlots().Num() : 0;
		for (int32 SlotIndex = 0; SlotIndex < NumSlots; ++SlotIndex)
		{
			const FInventorySlot Slot = Inventory->GetSlot(SlotIndex);
			if (Slot.ItemDef == ItemDef && Slot.Quantity > 0)
			{
				Moved += UDispatchInventoryLibrary::DepositSlotToDispatch(Dispatch, Inventory, SlotIndex, Slot.Quantity);
			}
		}
	}
	return DispatchInventoryBridgePrivate::DescribeItem(ItemDef, Moved, OutDeposited);
}

bool UDispatchInventoryLoadoutService::CanPlayerCarry_Implementation(const TSoftObjectPtr<UObject>& Item)
{
	return Cast<UItemDefinition>(Item.LoadSynchronous()) != nullptr;
}

bool UDispatchInventoryLoadoutService::GivePlayerItem_Implementation(AActor* Player, int32 StockpileIndex)
{
	const TArray<FDispatchStockpileItem> Items = Dispatch ? Dispatch->GetStockpileItems() : TArray<FDispatchStockpileItem>();
	UItemDefinition* Item = Items.IsValidIndex(StockpileIndex) ? Cast<UItemDefinition>(Items[StockpileIndex].Item.LoadSynchronous()) : nullptr;
	if (!Item || !Player || UInventoryFunctionLibrary::AddItemToActor(Player, Item, 1) <= 0)
	{
		return false;
	}
	Dispatch->TakeItemFromStockpile(StockpileIndex, 1);
	return true;
}

void UDispatchInventoryBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);
	if (Dispatch)
	{
		Service = NewObject<UDispatchInventoryLoadoutService>(this);
		Dispatch->SetLoadoutService(Service);
	}
}

void UDispatchInventoryBridgeSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		UDispatchSubsystem* Dispatch = GI->GetSubsystem<UDispatchSubsystem>();
		if (Dispatch && Dispatch->GetLoadoutService() == Service)
		{
			Dispatch->SetLoadoutService(nullptr);
		}
	}
	Service = nullptr;
	Super::Deinitialize();
}

// ---------------------------------------------------------------------------------------------
// Library

int32 UDispatchInventoryLibrary::CountSuppliesLeft(const UObject* WorldContextObject, const UItemDefinition* Item)
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(WorldContextObject);
	if (!Dispatch || !IsDispatchSupply(Item))
	{
		return 0;
	}
	const UDispatchSupplyFragment* Supply = Item->FindFragment<UDispatchSupplyFragment>();
	return FMath::FloorToInt32(Dispatch->GetStockpileAmount(Supply->Resource) / Supply->UnitsPerItem + UE_KINDA_SMALL_NUMBER);
}

int32 UDispatchInventoryLibrary::TakeSupplies(AActor* Player, UItemDefinition* Item, int32 Count)
{
	const int32 Wanted = FMath::Min(Count, CountSuppliesLeft(Player, Item));
	const int32 Given = Wanted > 0 ? UInventoryFunctionLibrary::AddItemToActor(Player, Item, Wanted) : 0;
	if (Given > 0)
	{
		const UDispatchSupplyFragment* Supply = Item->FindFragment<UDispatchSupplyFragment>();
		UDispatchSubsystem::Get(Player)->TakeFromStockpile(Supply->Resource, Supply->UnitsPerItem * Given);
	}
	return Given;
}

bool UDispatchInventoryLibrary::IsDispatchGear(const UItemDefinition* Item)
{
	return Item && Item->FindFragment<UDispatchGearFragment>() != nullptr;
}

bool UDispatchInventoryLibrary::IsDispatchSupply(const UItemDefinition* Item)
{
	const UDispatchSupplyFragment* Supply = Item ? Item->FindFragment<UDispatchSupplyFragment>() : nullptr;
	return Supply && Supply->Resource.IsValid() && Supply->UnitsPerItem > 0.f;
}

int32 UDispatchInventoryLibrary::DepositSlotToDispatch(const UObject* WorldContextObject, UInventoryComponent* Inventory, int32 SlotIndex, int32 Count, bool bAcceptAnyItem)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(WorldContextObject);
	if (!Dispatch || !Inventory || !Inventory->IsValidSlotIndex(SlotIndex) || Count <= 0)
	{
		return 0;
	}
	const FInventorySlot Slot = Inventory->GetSlot(SlotIndex);
	UItemDefinition* Item = Slot.ItemDef;
	if (!Item || Slot.Quantity <= 0)
	{
		return 0;
	}

	const UDispatchSupplyFragment* Supply = Item->FindFragment<UDispatchSupplyFragment>();
	const bool bSupply = Supply && Supply->Resource.IsValid() && Supply->UnitsPerItem > 0.f;
	if (!bSupply && !IsDispatchGear(Item) && !bAcceptAnyItem)
	{
		return 0;
	}

	int32 Moved = 0;
	const int32 Wanted = FMath::Min(Count, Slot.Quantity);
	for (int32 i = 0; i < Wanted; ++i)
	{
		if (!Inventory->RemoveOneFromSlot(SlotIndex))
		{
			break;
		}
		++Moved;
	}
	if (Moved == 0)
	{
		return 0;
	}

	if (bSupply)
	{
		Dispatch->AddToStockpile(Supply->Resource, Supply->UnitsPerItem * Moved);
	}
	else
	{
		const float Condition = Dispatch->GetLoadoutService()->GetDepositCondition(TSoftObjectPtr<UObject>(Item));
		Dispatch->AddItemToStockpile(TSoftObjectPtr<UObject>(Item), Moved, FMath::Clamp(Condition, 0.f, 1.f));
	}
	return Moved;
}

float UDispatchInventoryLibrary::DepositAllSupplies(const UObject* WorldContextObject, UInventoryComponent* Inventory)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(WorldContextObject);
	if (!Dispatch || !Inventory)
	{
		return 0.f;
	}
	float Units = 0.f;
	const int32 NumSlots = Inventory->GetSlots().Num();
	for (int32 SlotIndex = 0; SlotIndex < NumSlots; ++SlotIndex)
	{
		const FInventorySlot Slot = Inventory->GetSlot(SlotIndex);
		const UDispatchSupplyFragment* Supply = Slot.ItemDef ? Slot.ItemDef->FindFragment<UDispatchSupplyFragment>() : nullptr;
		if (!Supply || !Supply->Resource.IsValid() || Supply->UnitsPerItem <= 0.f || Slot.Quantity <= 0)
		{
			continue;
		}
		const int32 Moved = DepositSlotToDispatch(WorldContextObject, Inventory, SlotIndex, Slot.Quantity);
		Units += Supply->UnitsPerItem * Moved;
	}
	return Units;
}

int32 UDispatchInventoryLibrary::WithdrawFromDispatch(const UObject* WorldContextObject, UInventoryComponent* Inventory, int32 StockpileIndex, int32 Count)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(WorldContextObject);
	if (!Dispatch || !Inventory || Count <= 0)
	{
		return 0;
	}
	const TArray<FDispatchStockpileItem> Items = Dispatch->GetStockpileItems();
	if (!Items.IsValidIndex(StockpileIndex))
	{
		return 0;
	}
	UItemDefinition* Item = Cast<UItemDefinition>(Items[StockpileIndex].Item.LoadSynchronous());
	if (!Item)
	{
		return 0;
	}
	const int32 Wanted = FMath::Min(Count, Items[StockpileIndex].Count);
	const int32 Added = Inventory->AddItem(Item, Wanted);
	if (Added > 0)
	{
		Dispatch->TakeItemFromStockpile(StockpileIndex, Added);
	}
	return Added;
}
