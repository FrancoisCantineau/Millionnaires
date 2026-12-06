#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/Struct/WeaponMovementProperties.h"
#include "WeaponsManagerComponent.generated.h"

class AWeaponBase;
class ACharacter;
class UAnimInstance;

/**
 * Equips weapons on the owning character: spawns them, attaches them to the mesh socket
 * named in the weapon data, swaps the anim instance and the movement settings, and restores
 * the character's own settings when unequipping.
 *
 * Two styles:
 *  - EquipWeapon / UnequipWeapon: spawn a new weapon each time, destroy it on unequip.
 *  - EquipWeaponAlive / UnequipWeaponAlive: keep every spawned weapon (hidden) so its state
 *    (ammo, heat, durability) survives switching.
 */
UCLASS(ClassGroup = (Weapons), meta = (BlueprintSpawnableComponent))
class WEAPONSYSTEM_API UWeaponsManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponsManagerComponent();

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void EquipWeapon(TSubclassOf<AWeaponBase> WeaponClass);

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void UnequipWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void EquipWeaponAlive(TSubclassOf<AWeaponBase> WeaponClass);

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void UnequipWeaponAlive();

	UFUNCTION(BlueprintPure, Category = "Weapons")
	AWeaponBase* GetEquippedWeapon() const { return EquippedWeapon; }

protected:
	virtual void BeginPlay() override;

	AWeaponBase* SpawnWeapon(TSubclassOf<AWeaponBase> WeaponClass) const;
	/** Attaches the weapon and applies its anim instance and movement settings. */
	void ApplyWeapon(AWeaponBase* Weapon);
	/** Puts back the anim instance and movement settings the character had at BeginPlay. */
	void RestoreCharacterDefaults();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equip")
	TObjectPtr<AWeaponBase> EquippedWeapon = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equip")
	TObjectPtr<ACharacter> OwningCharacter = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equip")
	TSubclassOf<UAnimInstance> DefaultAnimInstance;

	/** Movement settings of the character without a weapon (read at BeginPlay). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equip")
	FWeaponMovementProperties DefaultMovement;

	UPROPERTY()
	TArray<TObjectPtr<AWeaponBase>> Inventory;
};
