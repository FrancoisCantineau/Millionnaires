#include "BagScreenWeaponsBridge.h"

#include "BagScreenSubsystem.h"
#include "Engine/World.h"
#include "ItemDefinition.h"
#include "Text/GameTextSettings.h"
#include "WeaponItemFragment.h"
#include "WeaponItemReceiverComponent.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/WeaponPickup.h"

#define LOCTEXT_NAMESPACE "BagScreenWeaponsBridge"

namespace BagScreenWeaponsPrivate
{
	using FWeaponDeed = TFunction<FText(UWeaponsManagerComponent&, AWeaponBase&)>;

	/** Runs Deed if the weapon is still carried. */
	static void AddAction(FBagEntry& Entry, UWeaponsManagerComponent& Manager, AWeaponBase& Weapon, FName Id, const FText& Label, int32 Order, FWeaponDeed Deed)
	{
		FBagAction& Action = Entry.Actions.AddDefaulted_GetRef();
		Action.Id = Id;
		Action.Label = Label;
		Action.Order = Order;
		Action.Run = [WeakManager = TWeakObjectPtr<UWeaponsManagerComponent>(&Manager), WeakWeapon = TWeakObjectPtr<AWeaponBase>(&Weapon), Deed]()
		{
			UWeaponsManagerComponent* Hands = WeakManager.Get();
			AWeaponBase* Held = WeakWeapon.Get();
			return Hands && Held && Hands->GetAllWeapons().Contains(Held) ? Deed(*Hands, *Held) : FText::GetEmpty();
		};
	}

	static FText GetState(const AWeaponBase& Weapon)
	{
		const UWeaponDurabilityComponent* Durability = Weapon.GetDurability();
		const FText Wear = Durability ? UWeaponDurabilityComponent::GetConditionText(Durability->GetCondition()) : FText::GetEmpty();
		const UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(Weapon.GetResourceComponent());
		if (!Ammo)
		{
			return Wear;
		}
		const FText Rounds = FText::Format(GameText::Get(TEXT("Bag.Weapon.Rounds"), LOCTEXT("Rounds", "loaded: {0}")), FText::AsNumber(Ammo->GetCurrentAmmo()));
		return Wear.IsEmpty() ? Rounds : FText::Format(GameText::Get(TEXT("Bag.Weapon.State"), LOCTEXT("State", "{0}, {1}")), Wear, Rounds);
	}
}

bool UBagScreenWeaponsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBagScreenWeaponsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(&InWorld))
	{
		Bag->OnGather.AddUObject(this, &UBagScreenWeaponsBridge::Gather);
		Bag->OnDescribe.AddUObject(this, &UBagScreenWeaponsBridge::Describe);
	}
}

void UBagScreenWeaponsBridge::Gather(AActor& User, TArray<FBagEntry>& Entries)
{
	const UWeaponsManagerComponent* Manager = User.FindComponentByClass<UWeaponsManagerComponent>();
	if (!Manager)
	{
		return;
	}
	for (AWeaponBase* Weapon : Manager->GetAllWeapons())
	{
		if (!IsValid(Weapon))
		{
			continue;
		}
		FBagEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Thing = Weapon;
		// Its picture and its words, if it came from an item.
		UItemDefinition* Item = Cast<UItemDefinition>(Weapon->Origin.LoadSynchronous());
		Entry.Item = Item;
		Entry.Description = Item ? Item->Description : FText::GetEmpty();
		Entry.Quantity = 1;
		Entry.Name = Weapon == Manager->GetEquippedWeapon()
			? FText::Format(GameText::Get(TEXT("Bag.Weapon.InHand"), LOCTEXT("InHand", "{0} (in hand)")), Weapon->GetDisplayName())
			: Weapon->GetDisplayName();
		Entry.Note = BagScreenWeaponsPrivate::GetState(*Weapon);
	}
}

void UBagScreenWeaponsBridge::Describe(AActor& User, FBagEntry& Entry)
{
	using namespace BagScreenWeaponsPrivate;
	UWeaponsManagerComponent* Manager = User.FindComponentByClass<UWeaponsManagerComponent>();
	if (!Manager)
	{
		return;
	}
	if (AWeaponBase* Weapon = Cast<AWeaponBase>(Entry.Thing.Get()))
	{
		if (Weapon == Manager->GetEquippedWeapon())
		{
			AddAction(Entry, *Manager, *Weapon, TEXT("Stow"), GameText::Get(TEXT("Bag.Weapon.Stow"), LOCTEXT("Stow", "Put away")), 0,
				[](UWeaponsManagerComponent& Hands, AWeaponBase&) { Hands.UnequipWeaponAlive(); return FText::GetEmpty(); });
		}
		else
		{
			AddAction(Entry, *Manager, *Weapon, TEXT("Equip"), GameText::Get(TEXT("Bag.Weapon.Equip"), LOCTEXT("Equip", "Take in hand")), 0,
				[](UWeaponsManagerComponent& Hands, AWeaponBase& Held) { Hands.EquipCarriedWeapon(&Held); return FText::GetEmpty(); });
		}
		const UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(Weapon->GetResourceComponent());
		const UWeaponItemFragment* Fragment = UWeaponItemFragment::Find(Cast<UItemDefinition>(Weapon->Origin.LoadSynchronous()));
		if (Ammo && Ammo->GetCurrentAmmo() > 0 && Fragment && !Fragment->AmmoItem.IsNull())
		{
			AddAction(Entry, *Manager, *Weapon, TEXT("Unload"), GameText::Get(TEXT("Bag.Weapon.Unload"), LOCTEXT("Unload", "Take the rounds out")), 10,
				[](UWeaponsManagerComponent&, AWeaponBase& Held)
				{
					return UWeaponItemReceiverComponent::UnloadIntoInventory(&Held) > 0
						? FText::GetEmpty()
						: GameText::Get(TEXT("Bag.NoRoom"), LOCTEXT("NoRoom", "No room for that in the bag."));
				});
		}
		AddAction(Entry, *Manager, *Weapon, TEXT("Drop"), GameText::Get(TEXT("Bag.Weapon.Drop"), LOCTEXT("Drop", "Put down")), 100,
			[](UWeaponsManagerComponent& Hands, AWeaponBase& Held)
			{
				return Hands.DropWeapon(&Held) ? FText::GetEmpty() : GameText::Get(TEXT("Bag.Drop.Failed"), LOCTEXT("Failed", "Not here."));
			});
		return;
	}

	// A weapon left in the bag: the hands were full when it was found.
	UWeaponItemReceiverComponent* Receiver = User.FindComponentByClass<UWeaponItemReceiverComponent>();
	if (!Entry.Inventory.IsValid() || !Receiver || !UWeaponItemFragment::Find(Entry.Item.Get()))
	{
		return;
	}
	FBagAction& Exchange = Entry.Actions.AddDefaulted_GetRef();
	Exchange.Id = TEXT("Exchange");
	Exchange.Label = GameText::Get(TEXT("Bag.Weapon.Exchange"), LOCTEXT("Exchange", "Take it, put down the one in hand"));
	Exchange.bEnabled = Manager->GetEquippedWeapon() != nullptr;
	Exchange.Help = GameText::Get(TEXT("Bag.Weapon.HandsFull"), LOCTEXT("HandsFull", "You carry as many weapons as you can. Take in hand the one to leave here."));
	Exchange.Run = [WeakManager = TWeakObjectPtr<UWeaponsManagerComponent>(Manager), Inventory = Entry.Inventory, Slot = Entry.SlotIndex,
		WeakReceiver = TWeakObjectPtr<UWeaponItemReceiverComponent>(Receiver), Help = Exchange.Help]()
	{
		UWeaponsManagerComponent* Hands = WeakManager.Get();
		UWeaponItemReceiverComponent* Unpacker = WeakReceiver.Get();
		if (!Hands || !Unpacker || !Hands->GetEquippedWeapon())
		{
			return Help;
		}
		if (!Hands->DropWeapon())
		{
			return GameText::Get(TEXT("Bag.Drop.Failed"), LOCTEXT("Failed", "Not here."));
		}
		Unpacker->UnpackSlot(Inventory.Get(), Slot);
		return FText::GetEmpty();
	};
}

#undef LOCTEXT_NAMESPACE
