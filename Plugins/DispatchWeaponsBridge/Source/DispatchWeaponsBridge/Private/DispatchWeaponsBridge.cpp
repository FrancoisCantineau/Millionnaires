#include "DispatchWeaponsBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "ItemDefinition.h"
#include "WeaponItemFragment.h"
#include "WeaponItemReceiverComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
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
	// Once every plugin has installed its own services.
	WorldHandle = FWorldDelegates::OnWorldInitializedActors.AddWeakLambda(this, [this](const FActorsInitializedParams& Params)
	{
		if (Params.World && Params.World->GetGameInstance() == GetGameInstance())
		{
			InstallService();
		}
	});
}

void UDispatchWeaponsBridge::InstallService()
{
	UDispatchLoadoutService* Current = Dispatch ? Dispatch->GetLoadoutService() : nullptr;
	if (!Current || Current == Service)
	{
		return;
	}
	Service = NewObject<UDispatchWeaponsLoadoutService>(this);
	Service->Inner = Current;
	Dispatch->SetLoadoutService(Service);
}

void UDispatchWeaponsBridge::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldHandle);
	if (Dispatch && Service && Dispatch->GetLoadoutService() == Service)
	{
		Dispatch->SetLoadoutService(Service->Inner);
	}
	Service = nullptr;
	if (Dispatch)
	{
		Dispatch->OnStockpileItemsChanged.RemoveDynamic(this, &UDispatchWeaponsBridge::HandleStockpileChanged);
	}
	// Static hook: with two game instances (play in editor), only the one still bound lets go.
	if (UWeaponItemReceiverComponent::ResolveItemState.IsBoundToObject(this))
	{
		UWeaponItemReceiverComponent::ResolveItemState.Unbind();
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

// ---------------------------------------------------------------------------------------------
// Loadout service

namespace DispatchWeaponsBridgePrivate
{
	/** Carried weapons the crew can use. */
	TArray<AWeaponBase*> StorableWeapons(const AActor* Player)
	{
		TArray<AWeaponBase*> Result;
		if (const UWeaponsManagerComponent* Holder = Player ? Player->FindComponentByClass<UWeaponsManagerComponent>() : nullptr)
		{
			for (AWeaponBase* Weapon : Holder->GetAllWeapons())
			{
				if (UDispatchWeaponsLibrary::CanStoreWeapon(Weapon))
				{
					Result.Add(Weapon);
				}
			}
		}
		return Result;
	}
}

bool UDispatchWeaponsLoadoutService::GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats)
{
	return Inner && Inner->GetGearStats(Item, OutStats);
}

void UDispatchWeaponsLoadoutService::OnGearBroken_Implementation(FName AgentId, const FDispatchLoadoutEntry& Entry)
{
	if (Inner)
	{
		Inner->OnGearBroken(AgentId, Entry);
	}
}

float UDispatchWeaponsLoadoutService::GetDepositCondition_Implementation(const TSoftObjectPtr<UObject>& Item)
{
	const UItemDefinition* ItemDef = Cast<UItemDefinition>(Item.LoadSynchronous());
	if (UWeaponItemFragment::Find(ItemDef))
	{
		// Still a bag item: its wear is only known once somebody takes a look at it.
		FRandomStream Random;
		Random.GenerateNewSeed();
		return FMath::Max(UWeaponItemFragment::RollFound(ItemDef, Random).Condition, 0.05f);
	}
	return Inner ? Inner->GetDepositCondition(Item) : 1.f;
}

bool UDispatchWeaponsLoadoutService::SupportsPlayerItems_Implementation()
{
	return true;
}

void UDispatchWeaponsLoadoutService::GetPlayerItems_Implementation(AActor* Player, TArray<FDispatchHaulEntry>& OutItems)
{
	OutItems.Reset();
	if (Inner)
	{
		Inner->GetPlayerItems(Player, OutItems);
	}
	for (const AWeaponBase* Weapon : DispatchWeaponsBridgePrivate::StorableWeapons(Player))
	{
		FDispatchHaulEntry* Line = OutItems.FindByPredicate([Weapon](const FDispatchHaulEntry& Entry) { return Entry.Item == Weapon->Origin; });
		if (!Line)
		{
			Line = &OutItems.AddDefaulted_GetRef();
			Line->Item = Weapon->Origin;
			Line->Count = 0;
		}
		++Line->Count;
	}
}

bool UDispatchWeaponsLoadoutService::DepositPlayerItem_Implementation(AActor* Player, const TSoftObjectPtr<UObject>& Item, FDispatchHaulEntry& OutDeposited)
{
	OutDeposited = FDispatchHaulEntry();
	if (Inner && !Inner->DepositPlayerItem(Player, Item, OutDeposited))
	{
		OutDeposited = FDispatchHaulEntry();
		OutDeposited.Count = 0;
	}
	bool bDone = OutDeposited.Count > 0;
	for (AWeaponBase* Weapon : DispatchWeaponsBridgePrivate::StorableWeapons(Player))
	{
		if (Weapon->Origin == Item && UDispatchWeaponsLibrary::StoreWeapon(Player->FindComponentByClass<UWeaponsManagerComponent>(), Weapon))
		{
			OutDeposited.Item = Item;
			++OutDeposited.Count;
			bDone = true;
		}
	}
	return bDone;
}

bool UDispatchWeaponsLoadoutService::CanPlayerCarry_Implementation(const TSoftObjectPtr<UObject>& Item)
{
	return Inner && Inner->CanPlayerCarry(Item);
}

bool UDispatchWeaponsLoadoutService::GivePlayerItem_Implementation(AActor* Player, int32 StockpileIndex)
{
	return Inner && Inner->GivePlayerItem(Player, StockpileIndex);
}

// ---------------------------------------------------------------------------------------------
// Library

bool UDispatchWeaponsLibrary::CanStoreWeapon(const AWeaponBase* Weapon)
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Weapon);
	const UWeaponDurabilityComponent* Durability = Weapon ? Weapon->GetDurability() : nullptr;
	if (!Dispatch || Weapon->Origin.IsNull())
	{
		return false;
	}
	FDispatchGearStats Stats;
	return Dispatch->GetLoadoutService()->GetGearStats(Weapon->Origin, Stats) && !(Durability && Durability->IsBroken());
}

bool UDispatchWeaponsLibrary::StoreWeapon(UWeaponsManagerComponent* Holder, AWeaponBase* Weapon)
{
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(Holder);
	if (!Holder || !Dispatch || !CanStoreWeapon(Weapon) || !Holder->GetAllWeapons().Contains(Weapon))
	{
		return false;
	}
	UWeaponItemReceiverComponent::UnloadIntoInventory(Weapon);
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
