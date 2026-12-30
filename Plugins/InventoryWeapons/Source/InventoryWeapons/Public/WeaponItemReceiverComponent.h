#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponItemReceiverComponent.generated.h"

class AWeaponBase;
class UItemDefinition;
struct FWeaponState;
class UInventoryComponent;
class UWeaponsManagerComponent;

/** Knows better than chance the state of a weapon item just received (it comes from a store): fills the state
 *  and returns true. */
DECLARE_DELEGATE_RetVal_TwoParams(bool, FResolveWeaponItemState, const UItemDefinition* /*Item*/, FWeaponState& /*OutState*/);

/**
 * Add it to a character with inventories and a Weapons Manager: a weapon item (UWeaponItemFragment) that
 * enters one of its inventories becomes a weapon in its hands, as long as there is room for it
 * (MaxCarriedWeapons). Without room it stays an item in the bag until a weapon is dropped.
 */
UCLASS(ClassGroup = (Weapons), meta = (BlueprintSpawnableComponent, DisplayName = "Weapon Item Receiver"))
class INVENTORYWEAPONS_API UWeaponItemReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponItemReceiverComponent();

	/** Takes the new weapon in hand when the hands are empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	bool bEquipWhenEmptyHanded = true;

	/** For the plugin that hands weapon items out of a store and remembers their wear. */
	static FResolveWeaponItemState ResolveItemState;

	/** Turns the weapon items in the bags into carried weapons, now. Returns how many. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	int32 UnpackWeapons();

	/** Turns the weapon item of this slot into a carried weapon, now. False without room or if it is not one. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	bool UnpackSlot(UInventoryComponent* Inventory, int32 SlotIndex);

	/** Moves the rounds left in Weapon into its holder's inventories (Ammo Item of the weapon item it came
	 *  from). Rounds without room stay in the weapon. Returns how many moved. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	static int32 UnloadIntoInventory(AWeaponBase* Weapon);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Slots change one by one during an add: look at the bags once it is over. */
	UFUNCTION()
	void ScheduleUnpack();

	void UnpackScheduled();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventoryComponent>> WatchedInventories;

	bool bScheduled = false;
};
