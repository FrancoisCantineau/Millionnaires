#pragma once

#include "NativeGameplayTags.h"

/**
 * Events published on the GameplayEventBus by creatures. Sender = the creature, Instigator = its
 * target (the player), Location = the creature, AdditionalTags = the creature's archetype tag.
 * Subscribe to "Event.Threat" with bIncludeChildTags to get them all.
 */
namespace CreatureAITags
{
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Noticed);    // the creature noticed the player
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Lost);       // the creature lost track of the player
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Hunting);    // active pursuit started
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Attack);     // an attack lands (or is launched)
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Moved);      // moved while unseen (light creature in the dark, shadow step)
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Frozen);     // a light-bound creature froze in the light
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Seen);       // the player sees the creature (start of a sighting)
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Reappeared); // the creature shows itself (behind the player)
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Lure);       // a lure sound was played
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Disturb);    // lights near Location should sputter (see bridges)
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Spawned);    // the director spawned a creature (signature)
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Heard);      // heard the player, does not know where they are yet
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Wounded);    // badly hurt, runs away
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Threat_Killed);     // died

	/** Pacing phases published by an ambience director (shared names, declared here too). */
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_BuildUp);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_Lull);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Atmosphere_Peak);

	/** Archetypes (Creature.Archetype.*): put the matching one on each archetype asset. */
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Archetype);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Archetype_Lightbound);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Archetype_Stalker);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Archetype_Listener);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Archetype_Mimic);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Archetype_Signature);

	/** Brain state tags (UCreatureBrainComponent::StateTags), shared between behaviours. */
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Frozen);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Hidden);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Ambush);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Revealed);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Emboldened);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Hunting);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Awakened);   // its lair went dark: senses the player from twice as far

	/** Director tokens (only a few creatures may hold one at a time). */
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Token_Reveal);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Token_Attack);
	CREATUREAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Token_ShadowStep);
}
