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
#include "CombatCoreTags.h"
#include "Components/PrimitiveComponent.h"
#include "GameplayEffect.h"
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
	bLastAttackHit = false;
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

	bLastAttackHit = true;
	UDamageStatic::ApplyImpactDamageToActor(CurrentDamageData, TargetActor, ImpactPoint);
	// Actors without health (breakable props, growth...) learn they were hit through the event bus.
	WeaponHitEvents::PublishHit(OwnerWeapon.Get(), TargetActor, ImpactPoint, UDamageStatic::GetDamageAmount(CurrentDamageData, -1.f));

	if (CurrentDamageData.Radius > 0.f)
	{
		UDamageStatic::ApplyRadialDamage(CurrentDamageData, ImpactPoint);
	}
}

bool UAttackExecutorBase::IsSolidHit(const FHitResult& Hit)
{
	const UPrimitiveComponent* Component = Hit.GetComponent();
	if (!Component || !Hit.GetActor())
	{
		return false;
	}
	return Component->GetCollisionObjectType() == ECC_Pawn
		|| Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block
		|| Component->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block;
}

FGameplayEffectSpecHandle UAttackExecutorBase::ScaleCurrentDamage(float Scale)
{
	const FGameplayEffectSpecHandle Original = CurrentDamageData.DamageSpec;
	const float Amount = UDamageStatic::GetDamageAmount(CurrentDamageData);
	if (Amount > 0.f && !FMath::IsNearlyEqual(Scale, 1.f))
	{
		FGameplayEffectSpec* Scaled = new FGameplayEffectSpec(*Original.Data.Get());
		Scaled->SetSetByCallerMagnitude(CombatCoreTags::Damage_Calculation, Amount * Scale);
		CurrentDamageData.DamageSpec = FGameplayEffectSpecHandle(Scaled); // the handle owns it
	}
	return Original;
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
