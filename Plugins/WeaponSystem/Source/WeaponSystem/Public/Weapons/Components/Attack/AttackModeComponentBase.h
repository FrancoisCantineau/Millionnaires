// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Header
 * Notes: Used as the basic implementation for weapons attack.
 * This will mainly allow to choose an attack mode easily.
 */


#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/WeaponBase.h"

#include "AttackModeComponentBase.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAttackExecuted, float, DamageMultiplier);

/** Base of a weapon's attack modes: when and how often the weapon fires, delegating the hit to an executor. */
UCLASS(Abstract, Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class WEAPONSYSTEM_API UAttackModeComponentBase : public UActorComponent
{
	GENERATED_BODY()

public:

	//** Functions */
	
	// Sets default values for this component's properties
	UAttackModeComponentBase();

	UFUNCTION(BlueprintCallable, Category = "Attack Mode")
	virtual void StartAttacking();
	
	UFUNCTION(BlueprintCallable, Category = "Attack Mode")
	virtual void StopAttacking();

	/** Lets go of the trigger without attacking (weapon put away): a charge is lost, a burst is cut. */
	virtual void AbortAttacking();

	UFUNCTION(BlueprintCallable, Category = "Attack Mode")
	virtual void Attack();

	/** True when the fire rate allows a new attack and the weapon is not reloading. */
	UFUNCTION(BlueprintPure, Category = "Attack Mode")
	virtual bool CanAttack() const;

	/** Attacks if CanAttack. Returns true if it did. */
	UFUNCTION(BlueprintCallable, Category = "Attack Mode")
	bool TryAttack();

	/** Seconds between two attacks: 1 / attack rate (weapon attribute set, else weapon data). */
	UFUNCTION(BlueprintPure, Category = "Attack Mode")
	float GetAttackCooldown() const;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	//** Properties */

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AWeaponBase> OwnerWeapon = nullptr;

	//If true, the weapon is currently attacking
	bool bIsAttacking = false;

	//Game time of last attack
	float TimeOfLastAttack = 0.0f;
	
	// Timer to handle full auto attack
	FTimerHandle ReattackTimer;

	//Cooldown based of attack speed
	float CooldownBetweenAttacks = 0.f;

	float DamagesMultiplier = 1.f;

	/** Full auto: called on a timer while the trigger is held. */
	void AutoAttack();

	

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
