// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Source
 * Notes: Used as the basic implementation for weapons attack.
 * This will mainly allow to choose an attack mode easily.
 */


#include "Weapons/Components/Attack/AttackModeComponentBase.h"
#include "WeaponSystemTags.h"
#include "WeaponSystemModule.h"


#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayTagContainer.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Abilities/GameplayAbilityTypes.h"

#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UAttackModeComponentBase::UAttackModeComponentBase()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}



// Called when the game starts
void UAttackModeComponentBase::BeginPlay()
{
	Super::BeginPlay();

	OwnerWeapon = Cast<AWeaponBase>(GetOwner());
	// ...
	
}

// Called every frame
void UAttackModeComponentBase::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UAttackModeComponentBase::StartAttacking()
{
	if (!OwnerWeapon || !OwnerWeapon->WeaponData)
	{
		UE_LOG(LogWeaponSystem, Error, TEXT("WeaponData is null on %s"), *GetName());
		return;
	}

	bIsAttacking = true;
	TryAttack();

	// Full auto: keep attacking at the fire rate while the trigger is held.
	if (OwnerWeapon->WeaponData->bFullAuto)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(ReattackTimer, this, &UAttackModeComponentBase::AutoAttack, FMath::Max(GetAttackCooldown(), 0.02f), true);
		}
	}
}

void UAttackModeComponentBase::AutoAttack()
{
	if (!bIsAttacking)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ReattackTimer);
		}
		return;
	}
	TryAttack();
}

bool UAttackModeComponentBase::TryAttack()
{
	if (!CanAttack())
	{
		return false;
	}
	Attack();
	return true;
}

float UAttackModeComponentBase::GetAttackCooldown() const
{
	float Rate = 0.f;
	if (OwnerWeapon)
	{
		if (const UWeaponAttributeSet* Attributes = OwnerWeapon->WeaponAttributesSet.Get())
		{
			Rate = Attributes->GetAttackRate();
		}
		if (Rate <= 0.f && OwnerWeapon->WeaponData)
		{
			Rate = OwnerWeapon->WeaponData->AttackRate;
		}
	}
	Rate *= OwnerWeapon ? OwnerWeapon->GetStatMods().Rate : 1.f;
	return Rate > 0.f ? 1.f / Rate : 0.f;
}

void UAttackModeComponentBase::StopAttacking()
{
	bIsAttacking = false;

	//Clears auto attack timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReattackTimer);
	}

	if (OwnerWeapon)
	{
		OwnerWeapon->InterruptAttack();
	}
	
}

void UAttackModeComponentBase::AbortAttacking()
{
	bIsAttacking = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReattackTimer);
	}
}

void UAttackModeComponentBase::Attack()
{
	if (!OwnerWeapon)
	{
		return;
	}

	if (const UWorld* World = GetWorld())
	{
		TimeOfLastAttack = World->GetTimeSeconds();
	}

	// Data weapons attack by themselves; weapon Blueprints ask the owner's fire ability.
	if (OwnerWeapon->UsesNativeFire())
	{
		OwnerWeapon->FireNative(DamagesMultiplier);
		return;
	}

	AActor* WeaponOwner = OwnerWeapon->GetOwner(); // Le joueur
	UAbilitySystemComponent* OwnerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(WeaponOwner);
    
	if (!OwnerASC)
		return;

	
	FGameplayEventData EventData;
	EventData.Instigator = WeaponOwner;
	EventData.Target = OwnerWeapon.Get();
	EventData.OptionalObject = this; 
	EventData.EventMagnitude = DamagesMultiplier; 
    
	
	OwnerASC->HandleGameplayEvent(
		WeaponSystemTags::Weapon_Fire, 
		&EventData
	);
	
}

bool UAttackModeComponentBase::CanAttack() const
{
	const UWorld* World = GetWorld();
	if (!World || !OwnerWeapon)
	{
		return false;
	}
	if (const UWeaponResourceComponentBase* Resource = OwnerWeapon->GetResourceComponent())
	{
		if (Resource->IsReloading() && !Resource->CanInterruptReload())
		{
			return false;
		}
	}
	// TimeOfLastAttack starts at 0: the first attack is always allowed.
	return TimeOfLastAttack <= 0.f || World->GetTimeSeconds() - TimeOfLastAttack >= GetAttackCooldown();
}
