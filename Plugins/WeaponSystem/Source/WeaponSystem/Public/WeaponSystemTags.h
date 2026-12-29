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

	/**
	 * Event bus: a weapon hit something (any actor, with or without health). Sender = the weapon,
	 * Instigator = its owner, Payload = the actor hit, Location = the impact, Magnitude = the
	 * weapon's base damage, Name = the weapon data's name, AdditionalTags = the weapon's DamageKinds
	 * + Weapon.Type.Melee or Weapon.Type.Ranged.
	 */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Hit);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Type_Melee);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Type_Ranged);

	/**
	 * Event bus, life of one weapon: Sender = the weapon, Instigator = its owner, Payload = the weapon,
	 * Name = the weapon data's name, AdditionalTags = its damage kinds and type.
	 * Fired: an attack happened (Magnitude = rounds left, -1 without ammo). Empty: the trigger clicked on an
	 * empty magazine (Magnitude = spare rounds). Reload: a reload, or one round of it, started.
	 * Jammed / JamCleared / Broken. Worn: it went down to a worse condition (Magnitude = 0 to 1 left).
	 * Repaired (Magnitude = 0 to 1 left). Taken / Dropped: it entered or left someone's hands.
	 */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Fired);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Empty);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Reload);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Jammed);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_JamCleared);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Broken);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Worn);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Repaired);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Taken);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weapon_Dropped);

	/** Inputs read by UWeaponTriggerComponent. */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Weapon_Attack);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Weapon_Reload);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Weapon_Next);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Weapon_Holster);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Weapon_Drop);

	/** Damage kinds a weapon can list in its data (DamageKinds). */
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Kind_Blade);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Kind_Blunt);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Kind_Fire);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Kind_Pierce);
	WEAPONSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Kind_Explosive);
}
