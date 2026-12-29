#include "WeaponSystemTags.h"

namespace WeaponSystemTags
{
	UE_DEFINE_GAMEPLAY_TAG(Data_Weapon_MaxAmmo, "Data.Weapon.MaxAmmo");
	UE_DEFINE_GAMEPLAY_TAG(Data_Weapon_CurrentAmmo, "Data.Weapon.CurrentAmmo");
	UE_DEFINE_GAMEPLAY_TAG(Data_Weapon_Damage, "Data.Weapon.Damage");
	UE_DEFINE_GAMEPLAY_TAG(Data_Weapon_AttackRate, "Data.Weapon.AttackRate");
	UE_DEFINE_GAMEPLAY_TAG(Data_Weapon_AttackRange, "Data.Weapon.AttackRange");
	UE_DEFINE_GAMEPLAY_TAG(Data_Weapon_ProjectilesCount, "Data.Weapon.ProjectilesCount");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Fire, "Weapon.Fire");
	UE_DEFINE_GAMEPLAY_TAG(Event_Weapon_Attack_End, "Event.Weapon.Attack.End");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Hit, "Event.Weapon.Hit", "A weapon hit an actor (Payload = actor hit, AdditionalTags = damage kinds + weapon type).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Fired, "Event.Weapon.Fired", "An attack happened (Magnitude = rounds left, -1 without ammo).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Empty, "Event.Weapon.Empty", "The trigger clicked on an empty magazine.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Reload, "Event.Weapon.Reload", "A reload started.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Jammed, "Event.Weapon.Jammed", "The weapon jammed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_JamCleared, "Event.Weapon.JamCleared", "The jam is cleared.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Broken, "Event.Weapon.Broken", "The weapon just broke.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Worn, "Event.Weapon.Worn", "The weapon went down to a worse condition.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Repaired, "Event.Weapon.Repaired", "The weapon was repaired.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Taken, "Event.Weapon.Taken", "A weapon entered someone's hands.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weapon_Dropped, "Event.Weapon.Dropped", "A weapon was dropped.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Weapon_Attack, "Action.Weapon.Attack", "Input: attack with the weapon in hand (held).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Weapon_Reload, "Action.Weapon.Reload", "Input: reload, or clear a jam.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Weapon_Next, "Action.Weapon.Next", "Input: next weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Weapon_Holster, "Action.Weapon.Holster", "Input: put the weapon away / take it out.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Weapon_Drop, "Action.Weapon.Drop", "Input: drop the weapon in hand.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Type_Melee, "Weapon.Type.Melee", "Melee weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Type_Ranged, "Weapon.Type.Ranged", "Ranged weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Blade, "Damage.Kind.Blade", "Cuts: knives, axes, machetes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Blunt, "Damage.Kind.Blunt", "Hits: clubs, pipes, wrenches.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Fire, "Damage.Kind.Fire", "Burns: flamethrowers, flares, incendiary rounds.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Pierce, "Damage.Kind.Pierce", "Pierces: bullets, bolts, nails.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Explosive, "Damage.Kind.Explosive", "Blasts: grenades, charges.");
}
