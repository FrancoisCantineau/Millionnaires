#pragma once

#include "CoreMinimal.h"
#include "Weapons/WeaponBase.h"
#include "DataWeapon.generated.h"

class UStaticMeshComponent;
class UWeaponViewMotionComponent;

/**
 * A weapon made of its data asset alone: no Blueprint, no fire ability, no animation needed. The trigger,
 * ammo and durability components are created from UWeaponData ("Data Weapon" categories), the shot leaves
 * from the holder's eyes, and Weapon View Motion moves the weapon in hand (kick, swing, reload).
 * One new weapon = one data asset, so a game or a roguelike can have dozens.
 * Spawn it through UWeaponsManagerComponent::GiveWeapon, or place one with its Weapon Data set.
 */
UCLASS(NotBlueprintable)
class WEAPONSYSTEM_API ADataWeapon : public AWeaponBase
{
	GENERATED_BODY()

public:
	ADataWeapon();

	virtual bool UsesNativeFire() const override { return true; }

	/** Builds the components from State.Data and restores the rest of State. Once, before FinishSpawning. */
	void Build(const FWeaponState& State);

	/** Spawns and builds a data weapon. Null if State has no data. */
	static ADataWeapon* Spawn(UWorld* World, const FWeaponState& State, AActor* Holder);

	virtual void PostInitializeComponents() override;
	virtual void OnAttachedToHolder(const FTransform& Rest) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWeaponViewMotionComponent> ViewMotion = nullptr;

private:
	bool bBuilt = false;
};
