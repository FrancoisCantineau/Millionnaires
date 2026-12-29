#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "Weapons/Struct/WeaponState.h"
#include "WeaponPickup.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * One precise weapon lying somewhere: its wear, rounds and quirks are kept. Interacting takes it; with full
 * hands it is exchanged for the weapon in hand. Dropped by UWeaponsManagerComponent::DropWeapon, or placed
 * by hand with its Weapon set.
 */
UCLASS(Blueprintable)
class WEAPONSYSTEM_API AWeaponPickup : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AWeaponPickup();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ExposeOnSpawn = "true"))
	FWeaponState Weapon;

	/** Changes the weapon and its mesh. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetWeapon(const FWeaponState& State);

	/** Lays the weapon on the floor in front of Holder (not behind a wall). */
	static AWeaponPickup* DropInFrontOf(const AActor& Holder, const FWeaponState& State);

	//~ IInteractionInterface
	virtual FText GetInteractionDisplayName_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** What the interaction trace hits: a weapon is thin. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class USphereComponent> Grip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StaticMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

private:
	void RefreshMesh();
};
