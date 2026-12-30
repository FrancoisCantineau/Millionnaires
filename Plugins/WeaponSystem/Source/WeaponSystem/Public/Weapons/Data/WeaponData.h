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
class UStaticMesh;
class UTexture2D;

class UGameplayEffect;
class UAttackExecutorBase;
/** Data of a weapon: name, type, icon, damage, range, rate, ammo, reload, mesh, socket, sounds, montage, anim instance, AI noise, movement while held and executor. */
UCLASS(BlueprintType)
class WEAPONSYSTEM_API UWeaponData : public UDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Info")
	FText WeaponName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Info")
	EWeaponType WeaponType;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Info")
	UTexture2D* WeaponIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Info")
	bool bFullAuto;

	/** What this weapon does to what it hits (Damage.Kind.Blade, .Blunt, .Fire, .Pierce, .Explosive).
	 *  Sent with Event.Weapon.Hit so other systems (breakable props, growth...) react to the kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Info", meta = (Categories = "Damage.Kind"))
	FGameplayTagContainer DamageKinds;
	
	/** GAS */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS")
	float BaseDamage = 50.f;
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS")
	float AttackRange = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS")
	TSubclassOf<UGameplayEffect> WeaponStatsEffect;

	UPROPERTY(EditAnywhere,BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> Effects;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	int32 ProjectilesPerShot = 1;
	
	//Attacks per 1 second
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS")
	float AttackRate = 1.f; 
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	int32 BaseAmmo = 30;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	int32 MaxAmmo = 30;
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged Stats", meta = (EditCondition = "WeaponType == EWeaponType::Ranged"))
	float ReloadTime = 2.f;
    
	/** SFX/VFX */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	USkeletalMesh* WeaponMesh;
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	USoundBase* AttackSound;
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	UParticleSystem* AttackVFX;

	/** Animations */
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	UAnimMontage* AttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimInstance;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FName AttachSocketName;


	/** Noise */
	/** Loudness of one attack for the AI hearing sense (1 = a normal gunshot, 0 = silent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0"))
	float NoiseLoudness = 1.f;

	/** How far the attack can be heard, in cm. 0 = the listener's own hearing range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0"))
	float NoiseRange = 3000.f;

	/** Movements */
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FWeaponMovementProperties MovementProperties;
	
	/** Executors */

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category = "Executor")
	UAttackExecutorBase* ExecutorType;

	// ---- Data weapons (ADataWeapon): everything below is read when the weapon is built from this asset
	// alone, without a Blueprint. Weapon Blueprints keep their own components and ignore it. ----

	/** How the trigger works. Full Auto (above) repeats an Instant trigger while it is held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Trigger")
	EWeaponTriggerMode TriggerMode = EWeaponTriggerMode::Instant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Trigger", meta = (ClampMin = "1", EditCondition = "TriggerMode == EWeaponTriggerMode::Burst"))
	int32 BurstCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Trigger", meta = (ClampMin = "0.02", EditCondition = "TriggerMode == EWeaponTriggerMode::Burst"))
	float BurstInterval = 0.1f;

	/** Seconds held for the full damage. Released sooner: the damage is reduced in proportion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Trigger", meta = (ClampMin = "0.05", EditCondition = "TriggerMode == EWeaponTriggerMode::Charge"))
	float ChargeTime = 1.f;

	/** Seconds between the trigger and the blow (the swing of a heavy tool). 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Trigger", meta = (ClampMin = "0"))
	float StrikeDelay = 0.f;

	/** Kind of round (Ammo.Pistol, Ammo.Shells...). Magazine = Max Ammo, starting rounds = Base Ammo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Ammo", meta = (Categories = "Ammo"))
	FGameplayTag AmmoType;

	/** Spare rounds kept by the weapon itself when its owner has no ammo source (no inventory bridge). -1 = infinite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Ammo", meta = (ClampMin = "-1"))
	int32 SpareAmmo = 0;

	/** Loads one round at a time (Reload Time each): firing interrupts it and keeps what is loaded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Ammo")
	bool bLoadsOneByOne = false;

	/** Half angle of the shots' cone in degrees, when the weapon is new. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Hit", meta = (ClampMin = "0", ClampMax = "45"))
	float SpreadAngle = 0.f;

	/** Creatures and characters a shot goes through after the first one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Hit", meta = (ClampMin = "0"))
	int32 Penetration = 0;

	/** Radius of the blast at the impact (cm). 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Hit", meta = (ClampMin = "0"))
	float ExplosionRadius = 0.f;

	/** Camera kick of an attack, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Hit", meta = (ClampMin = "0"))
	float RecoilPitch = 0.f;

	/** 0 = the weapon never wears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0"))
	float MaxDurability = 100.f;

	/** Lost per attack; a melee weapon only wears when it hits something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0"))
	float WearPerAttack = 1.f;

	/** Under this share of its durability the weapon can jam. 0 = never (melee). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0", ClampMax = "1"))
	float JamThreshold = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxJamChance = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0"))
	float JamClearTime = 1.2f;

	/** Share of the damage left when the weapon is about to break (a blunt blade). 1 = no loss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0", ClampMax = "1"))
	float WornDamageShare = 1.f;

	/** Share of the damage a broken weapon still does (a snapped handle). 0 = a broken weapon is useless. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Durability", meta = (ClampMin = "0", ClampMax = "1"))
	float BrokenDamageShare = 0.f;

	/** Shown when Weapon Mesh (skeletal) is empty, and by the pickup lying on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Presentation")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	/** Scale of Static Mesh, in hand and on the floor (placeholders made of simple shapes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Presentation")
	FVector StaticMeshScale = FVector::OneVector;

	/** Name of the owner's component whose socket (Attach Socket Name) holds the weapon, for a character with
	 *  first person arms. Empty or absent = the character mesh, then the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Presentation")
	FName AttachComponentName;

	/** Placement of the weapon on its socket. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Presentation")
	FTransform AttachOffset;

	/** Placement in front of the camera, when the owner has no mesh with the socket. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Presentation")
	FTransform CameraOffset = FTransform(FRotator::ZeroRotator, FVector(45.f, 18.f, -20.f));

	/** False = holding this weapon leaves the character's speed and rotation settings alone (first person). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Presentation")
	bool bOverrideMovement = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Sounds")
	TObjectPtr<USoundBase> EmptySound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Sounds")
	TObjectPtr<USoundBase> ReloadSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Sounds")
	TObjectPtr<USoundBase> JamSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Data Weapon|Sounds")
	TObjectPtr<USoundBase> BrokenSound = nullptr;
};
