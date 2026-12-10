#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "AmmoItemFragment.generated.h"

/**
 * Marks an item as ammunition: one item in a stack = one round of AmmoType. Add it to the Fragments of
 * the item definition (a stack of 9 mm rounds: Ammo.Pistol). Weapons whose ammo component has the same
 * AmmoType reload from it through UInventoryAmmoSourceComponent.
 */
UCLASS(meta = (DisplayName = "Ammo"))
class INVENTORYWEAPONS_API UAmmoItemFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo")
	FGameplayTag AmmoType;
};
