// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "WeaponBase" Source
 * Notes: Used as the basic implementation for weapons.
 */



#include "Weapons/WeaponBase.h"
#include "WeaponSystemTags.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "WeaponSystemModule.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/Character.h"
#include "Weapons/Components/Executor/AttackExecutorBase.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "Perception/AISense_Hearing.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"



#pragma region Setup

// Sets default values
AWeaponBase::AWeaponBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	/** Components setup */
	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	RootComponent = WeaponMesh;

	//Add the ability system component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(AscReplicationMode);
	
}

/**
* Called whenever the actor is modified
*/
void AWeaponBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();

	// The executor set in the data asset is a template shared by every weapon using that data:
	// give this weapon its own copy so per-attack state (beam, charge...) is not shared.
	if (WeaponData && WeaponData->ExecutorType)
	{
		AttackExecutor = DuplicateObject<UAttackExecutorBase>(WeaponData->ExecutorType, this);
		AttackExecutor->Initialize(this);
	}
	else
	{
		UE_LOG(LogWeaponSystem, Warning, TEXT("[Weapon] %s has no WeaponData or no Executor Type: it cannot attack."), *GetName());
	}

	if (!bAttributesInitialized)
	{
		InitializeWeaponAttributes();
		bAttributesInitialized = true;
	}
	
	if (IsValid(AbilitySystemComponent))
	{
		WeaponAttributesSet = AbilitySystemComponent->GetSet<UWeaponAttributeSet>();
	}
	
}

void AWeaponBase::InitializeWeaponAttributes()
{
	if (!AbilitySystemComponent || !WeaponData || !InitialStatsGameplayEffect) return;

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();

	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
		InitialStatsGameplayEffect,
		1.f,
		Context
	);

	if (!SpecHandle.IsValid()) return;
	
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_MaxAmmo, WeaponData->MaxAmmo);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_CurrentAmmo, WeaponData->BaseAmmo);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_Damage, WeaponData->BaseDamage);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_AttackRate, WeaponData->AttackRate);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_AttackRange, WeaponData->AttackRange);
	SpecHandle.Data->SetSetByCallerMagnitude(WeaponSystemTags::Data_Weapon_ProjectilesCount, WeaponData->ProjectilesPerShot);

	// Appliquer à l'ASC
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}


#pragma endregion

UAbilitySystemComponent* AWeaponBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

const FName AWeaponBase::AttackNoiseTag(TEXT("WeaponAttack"));

void AWeaponBase::PerformAttack(FWeaponContextStruct ContextStruct)
{
	// Optional durability: broken or jammed weapons don't attack, worn ones spread more.
	// Weapons without the component are unchanged.
	if (UWeaponDurabilityComponent* Durability = FindComponentByClass<UWeaponDurabilityComponent>())
	{
		if (!Durability->TryUse())
		{
			return;
		}
		const float SpreadMultiplier = Durability->GetSpreadMultiplier();
		ContextStruct.SpreadAngle *= SpreadMultiplier;
		ContextStruct.VerticalSpreadAngle *= SpreadMultiplier;
	}

	if (AttackExecutor)
	{
		AttackExecutor->ExecuteAttack(ContextStruct);
	}

	ReportAttackNoise();
	OnAttackPerformed.Broadcast();
}

void AWeaponBase::ReportAttackNoise() const
{
	if (!WeaponData || WeaponData->NoiseLoudness <= 0.f || !GetWorld())
	{
		return;
	}
	AActor* Shooter = GetOwner() ? GetOwner() : const_cast<AWeaponBase*>(this);
	UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), WeaponData->NoiseLoudness, Shooter, WeaponData->NoiseRange, AttackNoiseTag);
}

void AWeaponBase::RequestReload()
{
	if (UWeaponDurabilityComponent* Durability = FindComponentByClass<UWeaponDurabilityComponent>())
	{
		if (Durability->IsJammed())
		{
			Durability->ClearJam();
			return;
		}
	}
	if (UWeaponResourceComponentBase* Resource = GetResourceComponent())
	{
		Resource->Reload();
	}
}

UWeaponResourceComponentBase* AWeaponBase::GetResourceComponent() const
{
	return FindComponentByClass<UWeaponResourceComponentBase>();
}

void AWeaponBase::InterruptAttack()
{
	if (AttackExecutor)
	{
		AttackExecutor->EndAttackExecution();
	}
}
