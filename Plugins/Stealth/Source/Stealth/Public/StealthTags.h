#pragma once

#include "NativeGameplayTags.h"

namespace StealthTags
{
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Breath);  // held: hold one's breath
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Throw);

	/** On the event bus: Sender = the player, Location = where, Name = spot or object. */
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hid);
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Left);
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Found);        // pulled out of a hiding spot, Instigator = by whom
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Breath);       // a breath in a hiding spot, Magnitude = loudness
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_BreathHeld);
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gasp);         // out of air
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Thrown);
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Impact);       // a thrown object lands, Magnitude = loudness
	STEALTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_NoisyFloor);   // a step on a noisy floor
}
