#pragma once

#include "NativeGameplayTags.h"

/** Gameplay tags used by WeaponSystem, declared in C++ so the plugin works in any project. */
namespace WeaponSystemTags
{
	/** SetByCaller: magazine size, from the weapon data. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Weapon_MaxAmmo);
	/** SetByCaller: starting ammo, from the weapon data. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Weapon_CurrentAmmo);
	/** SetByCaller: base damage, from the weapon data. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Weapon_Damage);
	/** SetByCaller: attacks per second, from the weapon data. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Weapon_AttackRate);
	/** SetByCaller: range, from the weapon data. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Weapon_AttackRange);
	/** SetByCaller: projectiles per shot, from the weapon data. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Weapon_ProjectilesCount);
	/** Gameplay event sent to the weapon owner when an attack mode fires. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Fire);
	/** Gameplay event sent to the weapon owner when a held attack ends. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Attack_End);
}
