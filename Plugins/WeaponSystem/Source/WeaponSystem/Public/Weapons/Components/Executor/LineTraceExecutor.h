// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Header
 * Notes: Implements the logic for attack execution, this one is used for line trace attacks.
 */

#pragma once

#include "CoreMinimal.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"

#include "Weapons/Components/Executor/AttackExecutorBase.h"
#include "LineTraceExecutor.generated.h"

class USoundBase;



/** Attack executor for hitscan weapons: line traces from the muzzle, with spread. */
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WEAPONSYSTEM_API ULineTraceExecutor : public UAttackExecutorBase
{
	GENERATED_BODY()

public:

	void Initialize(AWeaponBase* Weapon) override;
	
	virtual void ExecuteAttack(FWeaponContextStruct ContextStruct) override;

	virtual void EndAttackExecution() override;

	virtual void OnHit(const FHitResult& Hit, FVector ImpactPoint, AActor* TargetActor) override;

protected :

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Line Trace")
	float TraceDistance = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Line Trace")
	UNiagaraSystem* TraceVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Line Trace")
	USoundBase* TraceSFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX")
	FString ParticleVariable = "None";
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Line Trace")
	UNiagaraComponent* TraceParticle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX")
	UNiagaraSystem* LaserBeamVFX;
};
