#include "Weapons/WeaponDamageEffect.h"

#include "GameplayAbilitySystem/Effects/DamageCalculation.h"

UWeaponDamageEffect::UWeaponDamageEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition Definition;
	Definition.CalculationClass = UDamageCalculation::StaticClass();
	Executions.Add(Definition);
}
