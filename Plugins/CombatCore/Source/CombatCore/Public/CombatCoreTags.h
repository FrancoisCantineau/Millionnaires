#pragma once

#include "NativeGameplayTags.h"

/** Gameplay tags used by CombatCore, declared in C++ so the plugin works in any project. */
namespace CombatCoreTags
{
	/** SetByCaller: current health applied by the init effect. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Base_Health_Current);
	/** SetByCaller: max health applied by the init effect. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Base_Health_Max);
	/** SetByCaller: base damage read by UDamageCalculation. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Calculation);
	/** Added when health reaches 0 (by the death ability). */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	/** Present while health is at or under 30%. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Health_Low);
	/** Frozen targets take double damage. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Freeze_Frozen);
	/** Abilities with this tag are triggered when health goes down. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayAbility_HitReaction);
	/** Abilities with this tag are triggered when health reaches 0. */
	COMBATCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayAbility_Death);
}
