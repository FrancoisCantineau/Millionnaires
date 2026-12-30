// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/Damages/DamageStatic.h"
#include "Engine/OverlapResult.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "CombatCoreTags.h"

FOnCombatDamageApplied UDamageStatic::OnDamageApplied;
FOnCombatModifyDamage UDamageStatic::OnModifyDamage;
FOnCombatActorDamaged UDamageStatic::OnActorDamaged;

namespace DamageStaticPrivate
{
	/** Applies the damage spec on Target, scaled by the OnModifyDamage listeners. False = nothing went through. */
	bool ApplyDamageSpec(const FDamageData& DamageData, AActor* Target, UAbilitySystemComponent* TargetASC, const FVector& Point)
	{
		if (!Target || !TargetASC || !DamageData.DamageSpec.IsValid() || !DamageData.DamageSpec.Data.IsValid())
		{
			return false;
		}
		float Multiplier = 1.f;
		UDamageStatic::OnModifyDamage.Broadcast(DamageData, Target, Multiplier);
		if (Multiplier <= 0.f)
		{
			return false;
		}
		const float Amount = UDamageStatic::GetDamageAmount(DamageData);
		if (Amount > 0.f && !FMath::IsNearlyEqual(Multiplier, 1.f))
		{
			// The spec is shared by every target of the attack: scale a copy.
			FGameplayEffectSpec Scaled(*DamageData.DamageSpec.Data.Get());
			Scaled.SetSetByCallerMagnitude(CombatCoreTags::Damage_Calculation, Amount * Multiplier);
			TargetASC->ApplyGameplayEffectSpecToSelf(Scaled);
		}
		else
		{
			TargetASC->ApplyGameplayEffectSpecToSelf(*DamageData.DamageSpec.Data.Get());
		}
		UDamageStatic::OnActorDamaged.Broadcast(DamageData, Target, Amount * Multiplier, Point);
		return true;
	}
}

float UDamageStatic::GetDamageAmount(const FDamageData& DamageData, float Fallback)
{
	if (DamageData.DamageSpec.IsValid() && DamageData.DamageSpec.Data.IsValid())
	{
		const float Value = DamageData.DamageSpec.Data->GetSetByCallerMagnitude(CombatCoreTags::Damage_Calculation, /*WarnIfNotFound*/ false, 0.f);
		if (!FMath::IsNearlyZero(Value))
		{
			return FMath::Abs(Value);
		}
	}
	return Fallback;
}

void UDamageStatic::ApplyImpactDamageToActor(const FDamageData& DamageData, AActor* TargetActor, FVector ImpactPoint)
{

	UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(DamageData.SourceActor);
	
	if (SourceASC && DamageData.ImpactCueTag.IsValid())
	{
		FGameplayCueParameters Params;
		Params.Location = ImpactPoint;
		Params.RawMagnitude = DamageData.Radius;

		SourceASC->ExecuteGameplayCue(
			DamageData.ImpactCueTag,
			Params
		);
	}
	
	if (!DamageData.SourceActor || !TargetActor)
		return;

	OnDamageApplied.Broadcast(DamageData, TargetActor, ImpactPoint, false);

	UAbilitySystemComponent* TargetASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);

	if (!TargetASC)
		return;
	
	for (auto& EffectClass : DamageData.AdditionalEffects)
	{
		if (!EffectClass) continue;

		FGameplayEffectContextHandle EffectContext =
			TargetASC->MakeEffectContext();

		FGameplayEffectSpecHandle SpecHandle =
			TargetASC->MakeOutgoingSpec(EffectClass, 1.f, EffectContext);

		if (SpecHandle.IsValid())
		{
			TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
	
	DamageStaticPrivate::ApplyDamageSpec(DamageData, TargetActor, TargetASC, ImpactPoint);
}

void UDamageStatic::ApplyRadialDamage(const FDamageData& DamageData, FVector OriginPoint)
{
	if (!DamageData.SourceActor || DamageData.Radius <= 0.f)
		return;

	UWorld* World = DamageData.SourceActor->GetWorld();
	if (!World)
		return;

	UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(DamageData.SourceActor);
	
	TArray<FOverlapResult> Overlaps;

	FCollisionShape Sphere=FCollisionShape::MakeSphere(DamageData.Radius);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(DamageData.SourceActor);

	World->OverlapMultiByChannel(
		Overlaps,
		OriginPoint,
		FQuat::Identity,
		ECC_Pawn,
		Sphere,
		Params
	);
	
	if (SourceASC && DamageData.ExplosionCueTag.IsValid())
	{
		FGameplayCueParameters CueParams;
		CueParams.Location = OriginPoint;
		CueParams.RawMagnitude = DamageData.Radius;

		SourceASC->ExecuteGameplayCue(
			DamageData.ExplosionCueTag,
			CueParams
		);
	}
	
	OnDamageApplied.Broadcast(DamageData, nullptr, OriginPoint, true);

	// One overlap per component: an actor with several colliding components must be damaged once.
	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Result : Overlaps)
	{
		AActor* HitActor = Result.GetActor();
		if (!HitActor || DamagedActors.Contains(HitActor)) continue;
		DamagedActors.Add(HitActor);
		
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
		DamageStaticPrivate::ApplyDamageSpec(DamageData, HitActor, TargetASC, OriginPoint);
	}
}
