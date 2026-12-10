#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/Interfaces/WeaponAmmoSourceInterface.h"
#include "InventoryAmmoSourceComponent.generated.h"

class UInventoryComponent;

/**
 * Add it to the character that carries the weapons (the player, a crew member): its weapons reload
 * from the ammo items (UAmmoItemFragment) found in every inventory of that character. Remove it and the
 * weapons use their own reserve again.
 */
UCLASS(ClassGroup = (Weapons), meta = (BlueprintSpawnableComponent, DisplayName = "Inventory Ammo Source"))
class INVENTORYWEAPONS_API UInventoryAmmoSourceComponent : public UActorComponent, public IWeaponAmmoSourceInterface
{
	GENERATED_BODY()

public:
	UInventoryAmmoSourceComponent();

	//~ IWeaponAmmoSourceInterface
	virtual int32 CountAmmo_Implementation(FGameplayTag AmmoType) const override;
	virtual int32 TakeAmmo_Implementation(FGameplayTag AmmoType, int32 Wanted) override;

private:
	TArray<UInventoryComponent*> GetInventories() const;
};
