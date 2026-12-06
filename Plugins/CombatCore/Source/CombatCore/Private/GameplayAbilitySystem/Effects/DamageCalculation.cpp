// Fill out your copyright notice in the Description page of Project Settings.

/*
* Millionaire Project, 2026
 * Created by:  "Francki"
 * Last Updated by: "Francki"
 * Class: "DamageCalculation" - Source
 * Notes: Custom basic damages gas calculation.
 */


#include "GameplayAbilitySystem/Effects/DamageCalculation.h"
#include "CombatCoreTags.h"
#include "CombatCoreModule.h"

UDamageCalculation::UDamageCalculation()
{
	RelevantAttributesToCapture.Add(DamageStatics().HealthDef);
}

void UDamageCalculation::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
    const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
    
    UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();
    UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
    
    if (!TargetASC || !SourceASC)
    {
        return;
    }
    
    float BaseDamage = 0.f;
    Spec.GetSetByCallerMagnitude(
        CombatCoreTags::Damage_Calculation, 
        false, 
        BaseDamage);
    
    if (BaseDamage == 0.f)
    {
        BaseDamage = 10.f; 
    }

    UE_LOG(LogCombatCore, Warning, TEXT("Base Damage: %f"), BaseDamage);
    
    FGameplayTag FrozenTag = CombatCoreTags::State_Freeze_Frozen;
    if (TargetASC->HasMatchingGameplayTag(FrozenTag))
    {
        BaseDamage *= 2.0f;
        
    }
    

    if (BaseDamage > 0.f)
    {
        OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
            DamageStatics().HealthProperty,
            EGameplayModOp::Additive,
            -BaseDamage));
    }
}