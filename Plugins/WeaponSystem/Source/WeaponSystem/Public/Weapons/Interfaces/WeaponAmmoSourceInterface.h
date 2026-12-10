#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "WeaponAmmoSourceInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UWeaponAmmoSourceInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Where a weapon takes its spare ammo from, when it is not kept in the weapon itself. Implemented by
 * the weapon owner or one of its components (InventoryWeapons bridge: the ammo boxes in the player's
 * inventory). A weapon whose ammo component has an AmmoType asks its owner through this interface;
 * without a source it uses its own reserve.
 */
class WEAPONSYSTEM_API IWeaponAmmoSourceInterface
{
	GENERATED_BODY()

public:
	/** Rounds of AmmoType available. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon|Ammo")
	int32 CountAmmo(FGameplayTag AmmoType) const;

	/** Removes up to Wanted rounds of AmmoType and returns how many were really taken. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon|Ammo")
	int32 TakeAmmo(FGameplayTag AmmoType, int32 Wanted);

	/** The first object implementing the interface: Actor itself, else one of its components. Null if none. */
	static UObject* FindSource(AActor* Actor);
};
