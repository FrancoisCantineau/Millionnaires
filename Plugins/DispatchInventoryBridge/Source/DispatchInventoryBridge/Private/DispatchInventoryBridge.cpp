#include "DispatchInventoryBridge.h"

#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Engine/GameInstance.h"
#include "InventoryComponent.h"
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

FGetDispatchDepositCondition UDispatchInventoryLibrary::GetDepositCondition;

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
		const float Condition = GetDepositCondition.IsBound() ? GetDepositCondition.Execute(Item) : 1.f;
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
