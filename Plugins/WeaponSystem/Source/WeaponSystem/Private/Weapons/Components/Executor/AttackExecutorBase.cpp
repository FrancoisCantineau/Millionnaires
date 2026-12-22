/*
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Class: "AttackExecutorBase" Source
 */

#include "Weapons/Components/Executor/AttackExecutorBase.h"
#include "WeaponSystemTags.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/WeaponHitEvents.h"
#include "Combat/Damages/DamageStatic.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"

void UAttackExecutorBase::Initialize(AWeaponBase* Weapon)
{
	OwnerWeapon = Weapon;
}

UWorld* UAttackExecutorBase::GetWorld() const
{
	// Executors live inside a weapon (or as a template in a data asset): use the weapon's world.
	return OwnerWeapon ? OwnerWeapon->GetWorld() : nullptr;
}

void UAttackExecutorBase::ExecuteAttack(FWeaponContextStruct ContextStruct)
{
	CurrentContextStruct = ContextStruct;
	CurrentDamageData = ContextStruct.DamageData;
}

void UAttackExecutorBase::OnHit(const FHitResult& Hit, FVector ImpactPoint, AActor* TargetActor)
{
	if (!TargetActor)
	{
		TargetActor = Hit.GetActor();
	}
	if (!TargetActor)
	{
		return;
	}

	UDamageStatic::ApplyImpactDamageToActor(CurrentDamageData, TargetActor, ImpactPoint);
	// Actors without health (breakable props, growth...) learn they were hit through the event bus.
	WeaponHitEvents::PublishHit(OwnerWeapon.Get(), TargetActor, ImpactPoint);

	if (CurrentDamageData.Radius > 0.f)
	{
		UDamageStatic::ApplyRadialDamage(CurrentDamageData, ImpactPoint);
	}
}

void UAttackExecutorBase::EndAttackExecution()
{
	AActor* OwnerActor = OwnerWeapon ? OwnerWeapon->GetOwner() : nullptr;
	if (!OwnerActor)
	{
		return;
	}

	FGameplayEventData EventData;
	EventData.Instigator = OwnerActor;
	EventData.Target = OwnerActor;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		OwnerActor,
		WeaponSystemTags::Event_Weapon_Attack_End,
		EventData);
}
