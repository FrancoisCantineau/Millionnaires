#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Weapons/Struct/WeaponMovementProperties.h"
#include "WeaponsManagerComponent.generated.h"

class AWeaponBase;
class ACharacter;
class UAnimInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnManagedWeaponEquipped, AWeaponBase*, Weapon);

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

	/** A weapon was just equipped (spawned or taken out). Upgrades, HUD... refresh on it. */
	UPROPERTY(BlueprintAssignable, Category = "Weapons")
	FOnManagedWeaponEquipped OnWeaponEquipped;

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

	/** Every weapon held (equipped or stowed). */
	UFUNCTION(BlueprintPure, Category = "Weapons")
	TArray<AWeaponBase*> GetAllWeapons() const;

	/**
	 * Gives every weapon (with its ammo, wear, jam) to Receiver: they are stowed on the receiver,
	 * which equips the first one if it had nothing in hand. Used when a body is searched.
	 * Returns how many weapons moved.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	int32 TransferWeaponsTo(UWeaponsManagerComponent* Receiver);

	/** Take the weapons of a body this owner searches (event bus LootTakenEvent with BodyContainerTag,
	 *  Sender = body, Instigator = searcher, as published by the loot system). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons|Loot")
	bool bTakeWeaponsFromSearchedBodies = true;

	/** Names resolved at runtime, so the loot plugin can be absent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons|Loot")
	FName LootTakenEvent = TEXT("Event.Loot.Taken");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons|Loot")
	FName BodyContainerTag = TEXT("Container.Body");

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Stows a weapon that came from someone else (owner, attachment, hidden). */
	void ReceiveWeapon(AWeaponBase* Weapon);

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

private:
	FGameplayTag LootTakenTag;
	FDelegateHandle LootTakenHandle;
};
