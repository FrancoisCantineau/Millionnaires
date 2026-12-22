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
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Type_Melee, "Weapon.Type.Melee", "Melee weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Type_Ranged, "Weapon.Type.Ranged", "Ranged weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Blade, "Damage.Kind.Blade", "Cuts: knives, axes, machetes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Blunt, "Damage.Kind.Blunt", "Hits: clubs, pipes, wrenches.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Fire, "Damage.Kind.Fire", "Burns: flamethrowers, flares, incendiary rounds.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Pierce, "Damage.Kind.Pierce", "Pierces: bullets, bolts, nails.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Kind_Explosive, "Damage.Kind.Explosive", "Blasts: grenades, charges.");
}
