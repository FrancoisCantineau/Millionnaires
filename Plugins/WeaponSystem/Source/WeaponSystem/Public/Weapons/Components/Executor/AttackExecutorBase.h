/*
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Class: "AttackExecutorBase" Header
 * Notes: How an attack reaches its targets (line trace, projectile, hit box...).
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Combat/Damages/Data/DamageData.h"
#include "Weapons/Struct/WeaponContextStruct.h"
#include "AttackExecutorBase.generated.h"

class AWeaponBase;

/**
 * How an attack reaches its targets. Set inline in the weapon data (Executor Type);
 * each weapon gets its own copy at BeginPlay, so executors can keep per-weapon state.
 * Children override ExecuteAttack and call OnHit for each target hit.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class WEAPONSYSTEM_API UAttackExecutorBase : public UObject
{
	GENERATED_BODY()

public:
	/** Executes the attack. Children call Super first (stores the context), then do the actual hit detection. */
	UFUNCTION(BlueprintCallable, Category = "Attack")
	virtual void ExecuteAttack(FWeaponContextStruct ContextStruct);

	/** Ends a held attack (beam...) and sends Event.Weapon.Attack.End to the weapon owner. */
	UFUNCTION(BlueprintCallable, Category = "Attack")
	virtual void EndAttackExecution();

	/** Binds the executor to its weapon. */
	virtual void Initialize(AWeaponBase* Weapon);

	virtual UWorld* GetWorld() const override;

	/** True when the last attack hit something (melee weapons only wear then). */
	bool DidLastAttackHit() const { return bLastAttackHit; }

protected:
	/** Applies the damage of the current attack to the target, then the radial damage if the attack has a radius. */
	UFUNCTION()
	virtual void OnHit(const FHitResult& Hit, FVector ImpactPoint, AActor* TargetActor);

	/** Associated weapon */
	UPROPERTY()
	TObjectPtr<AWeaponBase> OwnerWeapon = nullptr;

	/** True for what an attack stops on or hurts: pawns, and anything solid. False for trigger volumes. */
	static bool IsSolidHit(const FHitResult& Hit);

	/** Scales the damage of CurrentDamageData (several pellets on one target) and gives back the unscaled one. */
	FGameplayEffectSpecHandle ScaleCurrentDamage(float Scale);

	bool bLastAttackHit = false;

	FWeaponContextStruct CurrentContextStruct;
	FDamageData CurrentDamageData;

	/** Socket on the weapon mesh where shots start. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	FName MuzzleSocketName = TEXT("Muzzle");
};
