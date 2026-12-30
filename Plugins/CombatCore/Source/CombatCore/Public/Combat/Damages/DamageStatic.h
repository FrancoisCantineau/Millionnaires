// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Data/DamageData.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DamageStatic.generated.h"

/**
 * Damage applied through UDamageStatic (any weapon of WeaponSystem). Target = the actor hit, or null
 * for radial damage (Origin = DamageData.Origin / the impact point). For listeners that are not GAS
 * actors (destructible props, nests...): bridges bind to it, CombatCore itself does nothing with it.
 */
DECLARE_MULTICAST_DELEGATE_FourParams(FOnCombatDamageApplied, const FDamageData& /*DamageData*/, AActor* /*Target*/, const FVector& /*Point*/, bool /*bRadial*/);

/**
 * Asked for each target with health before its damage is applied: listeners multiply Multiplier (armour,
 * weak points, resistances by DamageData.DamageKinds). 0 or less = no damage at all.
 */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnCombatModifyDamage, const FDamageData& /*DamageData*/, AActor* /*Target*/, float& /*Multiplier*/);

/** A target with an ability system took Amount (after OnModifyDamage), by impact or by a blast. */
DECLARE_MULTICAST_DELEGATE_FourParams(FOnCombatActorDamaged, const FDamageData& /*DamageData*/, AActor* /*Target*/, float /*Amount*/, const FVector& /*Point*/);

/** Blueprint helpers to apply damage described by an FDamageData: on one actor at an impact point, or in a radius. */
UCLASS()
class COMBATCORE_API UDamageStatic : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
	static void ApplyImpactDamageToActor(const FDamageData& DamageData, AActor* TargetActor, FVector ImpactPoint);

	UFUNCTION(BlueprintCallable, Category="Combat|Damage")
	static void ApplyRadialDamage(const FDamageData& DamageData, FVector OriginPoint);

	/** Broadcast by both functions above, before GAS effects are applied (game thread). */
	static FOnCombatDamageApplied OnDamageApplied;

	/** Broadcast for each target with health, before its damage (game thread). */
	static FOnCombatModifyDamage OnModifyDamage;

	/** Broadcast for each target with health, after its damage (game thread). */
	static FOnCombatActorDamaged OnActorDamaged;

	/** The damage carried by DamageData (SetByCaller Damage.Calculation of its spec), else Fallback. */
	UFUNCTION(BlueprintPure, Category="Combat|Damage")
	static float GetDamageAmount(const FDamageData& DamageData, float Fallback = 0.f);
};
