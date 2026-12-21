#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of CreatureNests (all published by UCreatureNestSubsystem).
 * Every event: Name = nest id, AdditionalTags = the nest's zone + its kind (+ the damage kind),
 * Payload = the nest definition, Location = the nest's site when its level is loaded.
 *  - Event.Nest.Seeded          a new nest appeared (Magnitude = 0, or 1 when it came from a spread).
 *  - Event.Nest.Grew            it reached a new stage (Magnitude = stage index: 1 growing, 2 mature).
 *  - Event.Nest.Matured         it is mature: it spreads and may spawn creatures.
 *  - Event.Nest.Spread          a mature nest seeded another one (Name = the new nest's id).
 *  - Event.Nest.Damaged         it was hurt (Magnitude = health left 0..1).
 *  - Event.Nest.Destroyed       it is gone (Magnitude = 1 if it was mature).
 *  - Event.Nest.Discovered      the player (or a bridge) found it.
 *  - Event.Nest.CreatureSpawned a creature came out of it (Instigator = the creature).
 */
namespace CreatureNestsTags
{
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Seeded);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Grew);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Matured);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Spread);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Damaged);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Destroyed);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_Discovered);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Nest_CreatureSpawned);

	/** Root of nest kinds (Nest.Kind.Spore, Nest.Kind.Brood...: declared by the game). */
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Kind);

	/** What hurts a nest. Each nest kind has a multiplier per damage kind (resistances). */
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Fire);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Explosion);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Light);
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Impact);
	/** Abstract damage: a team sent to clean a zone (no level loaded). */
	CREATURENESTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Purge);
}
