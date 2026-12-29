#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Weapons/Struct/WeaponMovementProperties.h"
#include "Weapons/Struct/WeaponState.h"
#include "WeaponsManagerComponent.generated.h"

class AWeaponBase;
class AWeaponPickup;
class USceneComponent;
class UWeaponData;
class ACharacter;
class UAnimInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnManagedWeaponEquipped, AWeaponBase*, Weapon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCarriedWeaponsChanged);

/**
 * Equips weapons on the owning character: spawns them, attaches them to the mesh socket
 * named in the weapon data, swaps the anim instance and the movement settings, and restores
 * the character's own settings when unequipping.
 *
 * Two styles:
 *  - EquipWeapon / UnequipWeapon: spawn a new weapon each time, destroy it on unequip.
 *  - EquipWeaponAlive / UnequipWeaponAlive: keep every spawned weapon (hidden) so its state
 *    (ammo, heat, durability) survives switching.
 *  - GiveWeapon / GiveWeaponFromState: weapons made of a data asset, each with its own wear, rounds and
 *    quirks, up to MaxCarriedWeapons. Cycle, holster, drop on the floor (AWeaponPickup), hand over.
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

	/** A weapon was taken, dropped, handed over, or everything was restored. */
	UPROPERTY(BlueprintAssignable, Category = "Weapons")
	FOnCarriedWeaponsChanged OnWeaponsChanged;

	/** Weapons this character can carry. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons", meta = (ClampMin = "0"))
	int32 MaxCarriedWeapons = 0;

	/** Data weapons given at the start (a crew member's sidearm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons")
	TArray<FWeaponState> StartingWeapons;

	UFUNCTION(BlueprintPure, Category = "Weapons")
	bool HasRoomForWeapon() const;

	/** Gives a brand new weapon made of Data. Null when the hands are full. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	AWeaponBase* GiveWeapon(UWeaponData* Data, bool bEquip = true);

	/** Gives the weapon described by State (wear, rounds, quirks). Null when the hands are full. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	AWeaponBase* GiveWeaponFromState(const FWeaponState& State, bool bEquip = true);

	/** Takes out a carried weapon. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void EquipCarriedWeapon(AWeaponBase* Weapon);

	/** Next (or previous, Direction < 0) carried weapon; past the last one the hands are empty when
	 *  bWithEmptyHands. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void CycleWeapon(int32 Direction = 1, bool bWithEmptyHands = false);

	/** Puts the weapon away, or takes the last one out again. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void ToggleHolster();

	/** Takes a weapon away from this character and destroys it. OutState rebuilds it elsewhere. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	bool RemoveWeapon(AWeaponBase* Weapon, FWeaponState& OutState);

	/** Leaves a weapon on the floor in front of the character. Null = the weapon in hand. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	AWeaponPickup* DropWeapon(AWeaponBase* Weapon = nullptr);

	/** Every carried weapon, the one in hand first (saves). */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	TArray<FWeaponState> CaptureWeapons() const;

	/** Replaces every carried weapon. bEquipFirst: the first one goes in hand. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void RestoreWeapons(const TArray<FWeaponState>& States, bool bEquipFirst = true);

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
	 * which equips the first one if it had nothing in hand. Used when a body is searched. What the receiver
	 * has no room for (MaxCarriedWeapons) stays here.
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

	/** Bus events that make the owner let go of the weapon in hand when it is their Sender or Instigator: it went
	 *  down (its weapons stay on the body, out of sight, for whoever searches it), it blacked out with a finger on
	 *  the trigger, it took the controls of a machine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons|Loot")
	TArray<FName> StowOnEvents = { TEXT("Event.Crew.MemberDown"), TEXT("Event.Crew.BodyRestored"),
		TEXT("Event.Player.KnockedOut"), TEXT("Event.Remote.Linked") };

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Stows a weapon that came from someone else (owner, attachment, hidden). */
	void ReceiveWeapon(AWeaponBase* Weapon);

	AWeaponBase* SpawnWeapon(TSubclassOf<AWeaponBase> WeaponClass) const;
	/** Component and socket that hold Weapon, and its placement there. False = not a data weapon: use the mesh. */
	bool FindHoldPoint(const AWeaponBase& Weapon, USceneComponent*& OutParent, FName& OutSocket, FTransform& OutRest) const;
	/** Puts the weapon in hand away (hidden, trigger released). */
	void StowEquipped();
	void PublishTaken(const AWeaponBase* Weapon) const;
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
	/** What the weapon in hand changed on the character, to put back only that. */
	bool bAnimChanged = false;
	bool bMovementChanged = false;
	/** Weapon to take out again after a holster. */
	TWeakObjectPtr<AWeaponBase> LastEquipped;
	FGameplayTag LootTakenTag;
	FDelegateHandle LootTakenHandle;
	TArray<TPair<FGameplayTag, FDelegateHandle>> StowHandles;
};
