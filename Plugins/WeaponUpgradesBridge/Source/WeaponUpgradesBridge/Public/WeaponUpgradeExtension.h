#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "UpgradeExtension.h"
#include "WeaponUpgradeExtension.generated.h"

class AWeaponBase;
class UWeaponDurabilityComponent;

/**
 * Weapon stats upgrades can change. An upgrade whose Subjects list weapon data assets only changes those
 * weapons (the pistol's magazine); with no Subjects it changes every weapon. Base = the weapon Blueprint.
 *  Stat.Weapon.Magazine       UAmmoWeaponComponent::MaxMagazineSize (rounded)
 *  Stat.Weapon.ReloadTime     reload seconds (base: the component's, or the weapon data's when it uses it)
 *  Stat.Weapon.Reserve        MaxReserveAmmo when the weapon keeps its own reserve (not infinite)
 *  Stat.Weapon.Durability     UWeaponDurabilityComponent::MaxDurability (the condition in % is kept)
 *  Stat.Weapon.Wear           WearPerAttack
 *  Stat.Weapon.JamChance      MaxJamChance
 *  Stat.Weapon.JamClearTime   JamClearTime
 *  Stat.Weapon.Spread         MaxSpreadMultiplier (a worn weapon's inaccuracy), at least 1
 * Recipe actions:
 *  Upgrade.Action.RepairWeapon  repairs the most worn weapon the user carries by ActionMagnitude
 *                               durability points (0 = fully)
 */
namespace WeaponUpgradeTags
{
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_Magazine);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_ReloadTime);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_Reserve);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_Durability);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_Wear);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_JamChance);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_JamClearTime);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Weapon_Spread);
	WEAPONUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Action_RepairWeapon);
}

/** Applies weapon upgrades to the weapons of an upgrade receiver's UWeaponsManagerComponent, and repairs weapons. */
UCLASS()
class WEAPONUPGRADESBRIDGE_API UWeaponUpgradeExtension : public UUpgradeExtension
{
	GENERATED_BODY()

public:
	virtual void ApplyUpgrades(AActor* Actor) override;
	virtual void ForgetActor(AActor* Actor) override;

	virtual bool HandlesAction(FGameplayTag Action) const override;
	virtual bool CanPerformAction(FGameplayTag Action, const AActor* User, FText& OutReason) const override;
	virtual void PerformAction(FGameplayTag Action, float Magnitude, AActor* User, AActor* Station) override;

	/** Writes the upgraded stats on one weapon. */
	void ApplyToWeapon(AWeaponBase* Weapon);

private:
	UFUNCTION()
	void HandleWeaponEquipped(AWeaponBase* Weapon);

	/** The most worn (not full) weapon Actor carries, or null. */
	static UWeaponDurabilityComponent* FindMostWorn(const AActor* Actor);
};
