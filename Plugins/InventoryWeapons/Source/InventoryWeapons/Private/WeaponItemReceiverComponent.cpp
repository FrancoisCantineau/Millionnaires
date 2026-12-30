#include "WeaponItemReceiverComponent.h"

#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "InventoryTypes.h"
#include "ItemDefinition.h"
#include "WeaponItemFragment.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

FResolveWeaponItemState UWeaponItemReceiverComponent::ResolveItemState;

UWeaponItemReceiverComponent::UWeaponItemReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponItemReceiverComponent::BeginPlay()
{
	Super::BeginPlay();
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(GetOwner()))
	{
		if (Inventory)
		{
			Inventory->OnInventoryChangedDelegate.AddUniqueDynamic(this, &UWeaponItemReceiverComponent::ScheduleUnpack);
			WatchedInventories.Add(Inventory);
		}
	}
	if (UWeaponsManagerComponent* Manager = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr)
	{
		Manager->OnWeaponsChanged.AddUniqueDynamic(this, &UWeaponItemReceiverComponent::ScheduleUnpack);
	}
	ScheduleUnpack(); // starting items
}

void UWeaponItemReceiverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UInventoryComponent* Inventory : WatchedInventories)
	{
		if (Inventory)
		{
			Inventory->OnInventoryChangedDelegate.RemoveDynamic(this, &UWeaponItemReceiverComponent::ScheduleUnpack);
		}
	}
	WatchedInventories.Reset();
	if (UWeaponsManagerComponent* Manager = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr)
	{
		Manager->OnWeaponsChanged.RemoveDynamic(this, &UWeaponItemReceiverComponent::ScheduleUnpack);
	}
	Super::EndPlay(EndPlayReason);
}

void UWeaponItemReceiverComponent::ScheduleUnpack()
{
	UWorld* World = GetWorld();
	if (bScheduled || !World)
	{
		return;
	}
	bScheduled = true;
	World->GetTimerManager().SetTimerForNextTick(this, &UWeaponItemReceiverComponent::UnpackScheduled);
}

void UWeaponItemReceiverComponent::UnpackScheduled()
{
	UnpackWeapons();
	bScheduled = false; // the changes made by the unpacking itself do not ask for another one
}

int32 UWeaponItemReceiverComponent::UnpackWeapons()
{
	UWeaponsManagerComponent* Manager = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Manager)
	{
		return 0;
	}
	int32 Unpacked = 0;
	for (UInventoryComponent* Inventory : WatchedInventories)
	{
		for (int32 SlotIndex = 0; Inventory && Inventory->IsValidSlotIndex(SlotIndex) && Manager->HasRoomForWeapon(); )
		{
			const FInventorySlot Slot = Inventory->GetSlot(SlotIndex);
			if (Slot.Quantity <= 0 || !UWeaponItemFragment::Find(Slot.ItemDef))
			{
				++SlotIndex;
				continue;
			}
			if (!UnpackSlot(Inventory, SlotIndex))
			{
				return Unpacked;
			}
			++Unpacked;
		}
	}
	return Unpacked;
}

bool UWeaponItemReceiverComponent::UnpackSlot(UInventoryComponent* Inventory, int32 SlotIndex)
{
	UWeaponsManagerComponent* Manager = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Manager || !Inventory || !Inventory->IsValidSlotIndex(SlotIndex) || !Manager->HasRoomForWeapon())
	{
		return false;
	}
	const FInventorySlot Slot = Inventory->GetSlot(SlotIndex);
	const UItemDefinition* Item = Slot.ItemDef;
	if (Slot.Quantity <= 0 || !UWeaponItemFragment::Find(Item))
	{
		return false;
	}
	const bool bEquip = bEquipWhenEmptyHanded && !Manager->GetEquippedWeapon();
	FWeaponState State;
	if (!ResolveItemState.IsBound() || !ResolveItemState.Execute(Item, State))
	{
		FRandomStream Random;
		Random.GenerateNewSeed();
		State = UWeaponItemFragment::RollFound(Item, Random);
	}
	// The item leaves the bag only once the weapon is there.
	return Manager->GiveWeaponFromState(State, bEquip) && Inventory->RemoveOneFromSlot(SlotIndex);
}

int32 UWeaponItemReceiverComponent::UnloadIntoInventory(AWeaponBase* Weapon)
{
	UAmmoWeaponComponent* Ammo = Weapon ? Cast<UAmmoWeaponComponent>(Weapon->GetResourceComponent()) : nullptr;
	AActor* Holder = Weapon ? Weapon->GetOwner() : nullptr;
	if (!Ammo || !Holder || Ammo->CurrentMagazine <= 0)
	{
		return 0;
	}
	const UWeaponItemFragment* Fragment = UWeaponItemFragment::Find(Cast<UItemDefinition>(Weapon->Origin.LoadSynchronous()));
	UItemDefinition* AmmoItem = Fragment ? Fragment->AmmoItem.LoadSynchronous() : nullptr;
	if (!AmmoItem)
	{
		return 0;
	}
	const int32 Rounds = Ammo->Unload();
	const int32 Added = UInventoryFunctionLibrary::AddItemToActor(Holder, AmmoItem, Rounds);
	Ammo->RestoreRounds(Rounds - Added, -1);
	return Added;
}
