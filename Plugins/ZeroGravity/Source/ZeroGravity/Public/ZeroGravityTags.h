#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus events of Zero Gravity. Subscribe to "Event.Gravity" with child tags to get them all.
 *
 * Area events (Sender = the volume, Location = its centre, Name = its area tag name,
 * AdditionalTags = its area tag, Magnitude = the new gravity scale):
 *   Event.Gravity.Lost       the area just became weightless
 *   Event.Gravity.Restored   gravity is back (everything falls)
 *   Event.Gravity.Warning    unstable area: gravity returns in a moment (play a hum, flash a light)
 *   Event.Gravity.StateChanged  the area's state changed (Magnitude = 0 Normal, 1 Unstable, 2 Off)
 *
 * Body events (Sender = Instigator = the character):
 *   Event.Gravity.Body.Weightless  the character's area became weightless (Name = Float or Cling)
 *   Event.Gravity.Body.Grounded    it has gravity again
 *   Event.Gravity.Impact           it hit a wall or landed hard (Magnitude = impact speed, cm/s)
 */
namespace ZeroGravityTags
{
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_Lost);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_Restored);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_Warning);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_StateChanged);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_Body_Weightless);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_Body_Grounded);
	ZEROGRAVITY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Gravity_Impact);
}
