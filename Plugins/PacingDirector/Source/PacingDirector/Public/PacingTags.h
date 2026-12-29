#pragma once

#include "NativeGameplayTags.h"

/**
 * Published on the GameplayEventBus:
 *  - Event.Pacing.Calm / Rising / Crest  the phase changed
 *  - Event.Pacing.Nudge                  nothing has happened for too long (Magnitude = 1 to 3), and
 *                                        nobody in C++ did anything about it
 */
namespace PacingTags
{
	PACINGDIRECTOR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Pacing_Calm);
	PACINGDIRECTOR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Pacing_Rising);
	PACINGDIRECTOR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Pacing_Crest);
	PACINGDIRECTOR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Pacing_Nudge);
}
