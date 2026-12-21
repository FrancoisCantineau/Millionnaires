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
};
