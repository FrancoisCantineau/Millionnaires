// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "WeaponBase" Header
 * Notes: Used as the basic implementation for weapons.
 */


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

//*GAS */
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySystem/Attributes/WeaponAttributeSet.h"

#include "Weapons/Data/WeaponData.h"
#include "Weapons/Data/WeaponQuirk.h"
#include "Weapons/Struct/WeaponState.h"

#include "WeaponBase.generated.h"

class USkeletalMeshComponent;


struct FWeaponContextStruct;
class UAttackExecutorBase;
class UWeaponResourceComponentBase;
class UWeaponDurabilityComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponAttackPerformed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponStrikeStarted, float, StrikeDelay);
struct FGameplayEffectSpecHandle;

/** A weapon actor: data asset, attack mode, executor and resource (ammo or heat) as components, with optional durability and buffs. */
UCLASS(Blueprintable, Abstract)
class WEAPONSYSTEM_API AWeaponBase : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();

	/** Properties */

	//----Components----//
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponData> WeaponData = nullptr;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> WeaponMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const UWeaponAttributeSet> WeaponAttributesSet = nullptr;

	/** Functions */

	//* Returns the ability system component for this actor */
	virtual  UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Weapon")
	void CallAttack();
	
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void PerformAttack(FWeaponContextStruct ContextStruct);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void InterruptAttack();

	/** The reload key: clears a jam if the weapon is jammed (durability), else reloads its ammo. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void RequestReload();

	/** Ammo / heat component of this weapon, if any. */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	UWeaponResourceComponentBase* GetResourceComponent() const;

	/** An attack really happened (not blocked by a jam or a broken weapon): recoil, HUD, sounds. */
	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnWeaponAttackPerformed OnAttackPerformed;

	/** The trigger was pulled for good (data weapons): the blow lands StrikeDelay seconds later. */
	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnWeaponStrikeStarted OnStrikeStarted;

	// ---- Native fire (data weapons) ----

	/** True when the weapon attacks without the owner's fire ability (ADataWeapon). */
	virtual bool UsesNativeFire() const { return false; }

	/**
	 * One attack from the owner's eyes: checks the ammo, the jam and the durability, takes a round, then hits
	 * after the data's Strike Delay. Called by the attack mode. False = nothing left the weapon.
	 */
	bool FireNative(float DamageScale = 1.f);

	/** Pulls / releases the trigger of the weapon's attack mode component. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StartTrigger();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StopTrigger();

	/** The weapon was attached to its holder, at this placement relative to its socket. */
	virtual void OnAttachedToHolder(const FTransform& Rest) {}

	/** Put away, dropped or handed over: releases the trigger, stops the reload and the blow on its way. */
	void StopEverything();

	/** Where the weapon points: the player's camera, else the owner's eyes, else the weapon itself. */
	void GetAim(FVector& OutStart, FVector& OutDirection) const;

	// ---- State ----

	/** Quirks of this very weapon and their combined multipliers. */
	const TArray<TObjectPtr<UWeaponQuirk>>& GetQuirks() const { return Quirks; }
	const FWeaponStatMods& GetStatMods() const { return StatMods; }

	/** How the one who holds it handles it: multiplies the spread and the reload time (1 = like anybody). */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetHandling(float SpreadMultiplier, float ReloadTimeMultiplier);

	float GetHandlingReloadTime() const { return HandlingReloadTime; }

	/** Name with the quirks: "Revolver (bent sight)". */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	FText GetDisplayName() const;

	/** Everything needed to rebuild this weapon later (save, drop, storage). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	FWeaponState CaptureState() const;

	/** Wear, rounds and jam of a captured weapon. Quirks are set when the weapon is built. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	virtual void ApplyState(const FWeaponState& State);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	UWeaponDurabilityComponent* GetDurability() const;

	/** Asset this weapon came from (FWeaponState::Origin). */
	UPROPERTY()
	TSoftObjectPtr<UObject> Origin;

	/** Tag of the noise reported to the AI hearing sense for each attack. */
	static const FName AttackNoiseTag;

	virtual void OnConstruction(const FTransform& Transform) override;

	USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }

	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void InitializeWeaponAttributes();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void SetQuirks(const TArray<TSoftObjectPtr<UWeaponQuirk>>& InQuirks);

	/** The attack itself, once the strike delay is over. */
	void Strike(float DamageScale);

	UFUNCTION()
	void HandleJammed();
	UFUNCTION()
	void HandleJamCleared();
	UFUNCTION()
	void HandleBroken();
	UFUNCTION()
	void HandleDurabilityChanged(float Current, float Max);

	UPROPERTY()
	TArray<TObjectPtr<UWeaponQuirk>> Quirks;

	FWeaponStatMods StatMods;

	/** SetHandling. Not saved: whoever holds the weapon says it again. */
	float HandlingSpread = 1.f;
	float HandlingReloadTime = 1.f;

	FTimerHandle StrikeTimer;
	/** Last condition announced (EWeaponCondition), and last durability in percent. */
	uint8 LastCondition = 0;
	float LastDurability = -1.f;

	/** Reports the attack to the AI hearing sense, with the loudness and range of the weapon data. */
	void ReportAttackNoise() const;

	UPROPERTY(BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAttackExecutorBase> AttackExecutor = nullptr;
	
	//* GAS */
	
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AbilitySystem")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AbilitySystem")
	EGameplayEffectReplicationMode AscReplicationMode = EGameplayEffectReplicationMode::Mixed;
	
	UPROPERTY()
	bool bAttributesInitialized = false;

	UPROPERTY(EditDefaultsOnly, Category = "GAS")
	TSubclassOf<UGameplayEffect> InitialStatsGameplayEffect;
	
	//* END GAS */

};
