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

#include "WeaponBase.generated.h"

class USkeletalMeshComponent;


struct FWeaponContextStruct;
class UAttackExecutorBase;
class UWeaponResourceComponentBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponAttackPerformed);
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
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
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

	/** Tag of the noise reported to the AI hearing sense for each attack. */
	static const FName AttackNoiseTag;

	virtual void OnConstruction(const FTransform& Transform) override;

	USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }

	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void InitializeWeaponAttributes();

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
