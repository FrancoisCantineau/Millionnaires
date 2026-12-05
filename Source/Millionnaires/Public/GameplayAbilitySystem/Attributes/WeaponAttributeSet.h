// Fill out your copyright notice in the Description page of Project Settings.

/*
 * Millionaire Project, 2026
 * Created by:  "Francki"
 * Last Updated by: "Francki"
 * Class: "BaseAttributeSet" - Header
 * Notes: Hold weapon attributes, the basic ones, for the GAS system mainly. Such as fire rate, etc
 */

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySystem/Attributes/AttributeAccessors.h"
#include "WeaponAttributeSet.generated.h"



UCLASS()
class MILLIONNAIRES_API UWeaponAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData AmmoInMag;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, AmmoInMag)

	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData MaxAmmoInMag;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, MaxAmmoInMag)

	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData AmmoReserve;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, AmmoReserve)

	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData MaxAmmoReserve;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, MaxAmmoReserve)

	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData AttackRate;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, AttackRate)
	
	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData AttackRange;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, AttackRange)

	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData WeaponDamage;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, WeaponDamage)
	
	UPROPERTY(BlueprintReadOnly, Category="Weapon|Ammo")
	FGameplayAttributeData ProjectileCountPerAttack;
	ATTRIBUTE_ACCESSORS(UWeaponAttributeSet, ProjectileCountPerAttack)

};

