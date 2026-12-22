// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Header
 * Notes: Datas for each weapon. Will be used by the weapon  base class and its related components
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"

#include "Weapons/Enum/WeaponsEnum.h"
#include "Weapons/Struct/WeaponMovementProperties.h"

#include "WeaponData.generated.h"

class UAnimInstance;
class UAnimMontage;
class UParticleSystem;
class USkeletalMesh;
class USoundBase;
class UTexture2D;

class UGameplayEffect;
class UAttackExecutorBase;
/** Data of a weapon: name, type, icon, damage, range, rate, ammo, reload, mesh, socket, sounds, montage, anim instance, AI noise, movement while held and executor. */
UCLASS(BlueprintType)
class WEAPONSYSTEM_API UWeaponData : public UDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Info")
	FText WeaponName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Info")
	EWeaponType WeaponType;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Info")
	UTexture2D* WeaponIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Info")
	bool bFullAuto;

	/** What this weapon does to what it hits (Damage.Kind.Blade, .Blunt, .Fire, .Pierce, .Explosive).
	 *  Sent with Event.Weapon.Hit so other systems (breakable props, growth...) react to the kind. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Info", meta = (Categories = "Damage.Kind"))
	FGameplayTagContainer DamageKinds;
	
	/** GAS */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	float BaseDamage = 50.f;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	float AttackRange = 200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TSubclassOf<UGameplayEffect> WeaponStatsEffect;

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> Effects;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	int32 ProjectilesPerShot = 1;
	
	//Attacks per 1 second
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	float AttackRate = 1.f; 
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	int32 BaseAmmo = 30;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	int32 MaxAmmo = 30;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	float ReloadTime = 2.f;
    
	/** SFX/VFX */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	USkeletalMesh* WeaponMesh;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	USoundBase* AttackSound;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	UParticleSystem* AttackVFX;

	/** Animations */
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	UAnimMontage* AttackMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimInstance;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	FName AttachSocketName;


	/** Noise */
	/** Loudness of one attack for the AI hearing sense (1 = a normal gunshot, 0 = silent). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0"))
	float NoiseLoudness = 1.f;

	/** How far the attack can be heard, in cm. 0 = the listener's own hearing range. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0"))
	float NoiseRange = 3000.f;

	/** Movements */
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	FWeaponMovementProperties MovementProperties;
	
	/** Executors */

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category = "Executor")
	UAttackExecutorBase* ExecutorType;
	
};
