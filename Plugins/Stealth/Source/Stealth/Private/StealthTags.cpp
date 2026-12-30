#include "StealthTags.h"

namespace StealthTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Breath, "Action.Breath", "Held: hold one's breath.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Throw, "Action.Throw", "Throw something to make a noise elsewhere.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hid, "Event.Stealth.Hid", "The player got into a hiding spot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Left, "Event.Stealth.Left", "The player got out of a hiding spot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Found, "Event.Stealth.Found", "The player was pulled out of a hiding spot (Instigator = by whom).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Breath, "Event.Stealth.Breath", "A breath, in a hiding spot (Magnitude = loudness).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_BreathHeld, "Event.Stealth.BreathHeld", "The player holds their breath.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Gasp, "Event.Stealth.Gasp", "The player ran out of air and gasps.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Thrown, "Event.Stealth.Thrown", "The player threw something.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Impact, "Event.Stealth.Impact", "A thrown object hit something (Magnitude = loudness).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_NoisyFloor, "Event.Stealth.NoisyFloor", "A step on a noisy floor (grating, broken glass).");
}
