#include "DispatchWeaponsBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchInventoryBridge.h"
#include "ItemDefinition.h"
#include "WeaponItemFragment.h"
#include "WeaponItemReceiverComponent.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"

#include "GameFramework/Actor.h"

namespace DispatchWeaponsBridgePrivate
{
	/** Frames between leaving the armory and reaching the hands (the weapon item receiver waits one). */
	constexpr uint64 MaxFrames = 4;

	/** Units of Item in this condition. */
	int32 CountOf(const TArray<FDispatchStockpileItem>& Lines, const FDispatchStockpileItem& Like)
	{
		int32 Count = 0;
		for (const FDispatchStockpileItem& Line : Lines)
		{
			if (Line.Item == Like.Item && FMath::IsNearlyEqual(Line.Condition01, Like.Condition01, 0.005f))
			{
				Count += Line.Count;
			}
		}
		return Count;
	}
}

void UDispatchWeaponsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);
	if (Dispatch)
	{
		Known = Dispatch->GetStockpileItems();
		Dispatch->OnStockpileItemsChanged.AddUniqueDynamic(this, &UDispatchWeaponsBridge::HandleStockpileChanged);
	}
	UWeaponItemReceiverComponent::ResolveItemState.BindUObject(this, &UDispatchWeaponsBridge::ResolveItemState);
	UDispatchInventoryLibrary::GetDepositCondition.BindStatic(&UDispatchWeaponsBridge::GetDepositCondition);
}

void UDispatchWeaponsBridge::Deinitialize()
{
	if (Dispatch)
	{
		Dispatch->OnStockpileItemsChanged.RemoveDynamic(this, &UDispatchWeaponsBridge::HandleStockpileChanged);
	}
	// Static hooks: with two game instances (play in editor), only the one still bound lets go.
	if (UWeaponItemReceiverComponent::ResolveItemState.IsBoundToObject(this))
	{
		UWeaponItemReceiverComponent::ResolveItemState.Unbind();
		UDispatchInventoryLibrary::GetDepositCondition.Unbind();
	}
	Known.Reset();
	JustTaken.Reset();
	Dispatch = nullptr;
	Super::Deinitialize();
}

void UDispatchWeaponsBridge::HandleStockpileChanged()
{
	using namespace DispatchWeaponsBridgePrivate;
	const TArray<FDispatchStockpileItem> Now = Dispatch ? Dispatch->GetStockpileItems() : TArray<FDispatchStockpileItem>();
	JustTaken.RemoveAll([](const FTakenWeapon& Taken) { return GFrameCounter - Taken.Frame > MaxFrames; });
	TArray<FDispatchStockpileItem> Seen;
	for (const FDispatchStockpileItem& Before : Known)
	{
		if (CountOf(Seen, Before) > 0)
		{
			continue; // two lines alike are counted together
		}
		Seen.Add(Before);
		const int32 Gone = CountOf(Known, Before) - CountOf(Now, Before);
		for (int32 Index = 0; Index < Gone; ++Index)
		{
			FTakenWeapon& Taken = JustTaken.AddDefaulted_GetRef();
			Taken.Item = Before.Item;
			Taken.Condition01 = Before.Condition01;
			Taken.Frame = GFrameCounter;
		}
	}
	Known = Now;
}

bool UDispatchWeaponsBridge::ResolveItemState(const UItemDefinition* Item, FWeaponState& OutState)
{
	const FSoftObjectPath Path(Item);
	for (int32 Index = 0; Index < JustTaken.Num(); ++Index)
	{
		if (JustTaken[Index].Item.ToSoftObjectPath() == Path && GFrameCounter - JustTaken[Index].Frame <= DispatchWeaponsBridgePrivate::MaxFrames)
		{
			OutState = UWeaponItemFragment::MakeState(Item, JustTaken[Index].Condition01);
			JustTaken.RemoveAt(Index);
			return OutState.IsValid();
		}
	}
	return false;
}

float UDispatchWeaponsBridge::GetDepositCondition(const UItemDefinition* Item)
{
	if (!UWeaponItemFragment::Find(Item))
	{
		return 1.f;
	}
	FRandomStream Random;
	Random.GenerateNewSeed();
	return FMath::Max(UWeaponItemFragment::RollFound(Item, Random).Condition, 0.05f);
}

bool UDispatchWeaponsLibrary::CanStoreWeapon(const AWeaponBase* Weapon)
{
	const UItemDefinition* Item = Weapon ? Cast<UItemDefinition>(Weapon->Origin.LoadSynchronous()) : nullptr;
	const UWeaponDurabilityComponent* Durability = Weapon ? Weapon->GetDurability() : nullptr;
	return UDispatchInventoryLibrary::IsDispatchGear(Item) && !(Durability && Durability->IsBroken());
}

bool UDispatchWeaponsLibrary::StoreWeapon(UWeaponsManagerComponent* Holder, AWeaponBase* Weapon)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Holder);
	if (!Holder || !Dispatch || !CanStoreWeapon(Weapon) || !Holder->GetAllWeapons().Contains(Weapon))
	{
		return false;
	}
	UWeaponItemReceiverComponent::UnloadIntoInventory(Weapon);
	if (UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(Weapon->GetResourceComponent()))
	{
		// No room in the bags: the rounds go to the stores rather than nowhere.
		const UWeaponItemFragment* Fragment = UWeaponItemFragment::Find(Cast<UItemDefinition>(Weapon->Origin.LoadSynchronous()));
		const UItemDefinition* AmmoItem = Fragment ? Fragment->AmmoItem.LoadSynchronous() : nullptr;
		const UDispatchSupplyFragment* Supply = AmmoItem ? AmmoItem->FindFragment<UDispatchSupplyFragment>() : nullptr;
		if (Supply && Supply->Resource.IsValid() && Ammo->CurrentMagazine > 0)
		{
			Dispatch->AddToStockpile(Supply->Resource, Supply->UnitsPerItem * static_cast<float>(Ammo->Unload()));
		}
	}
	FWeaponState State;
	if (!Holder->RemoveWeapon(Weapon, State))
	{
		return false;
	}
	Dispatch->AddItemToStockpile(State.Origin, 1, State.Condition >= 0.f ? State.Condition : 1.f);
	return true;
}

int32 UDispatchWeaponsLibrary::FindBestWeapon(const UObject* WorldContextObject)
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(WorldContextObject);
	if (!Dispatch)
	{
		return INDEX_NONE;
	}
	int32 Best = INDEX_NONE;
	const TArray<FDispatchStockpileItem> Lines = Dispatch->GetStockpileItems();
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		if (Lines[Index].Count > 0 && UWeaponItemFragment::Find(Cast<UItemDefinition>(Lines[Index].Item.LoadSynchronous()))
			&& (Best == INDEX_NONE || Lines[Index].Condition01 > Lines[Best].Condition01))
		{
			Best = Index;
		}
	}
	return Best;
}

bool UDispatchWeaponsLibrary::TakeWeapon(UWeaponsManagerComponent* Holder, int32 StockpileIndex)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Holder);
	const TArray<FDispatchStockpileItem> Lines = Dispatch ? Dispatch->GetStockpileItems() : TArray<FDispatchStockpileItem>();
	if (!Holder || !Lines.IsValidIndex(StockpileIndex) || !Holder->HasRoomForWeapon())
	{
		return false;
	}
	const FWeaponState State = UWeaponItemFragment::MakeState(Cast<UItemDefinition>(Lines[StockpileIndex].Item.LoadSynchronous()), Lines[StockpileIndex].Condition01);
	if (!State.IsValid() || !Holder->GiveWeaponFromState(State))
	{
		return false;
	}
	Dispatch->TakeItemFromStockpile(StockpileIndex, 1);
	return true;
}
