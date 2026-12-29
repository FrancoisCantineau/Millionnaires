#pragma once

#include "NativeGameplayTags.h"

/**
 * Events of the shortcuts on the GameplayEventBus. AdditionalTags = the shortcut's tag; Sender = the
 * actor in the level (none if it opened from afar); Instigator = who did it.
 */
namespace ShortcutTags
{
	/** Listened to: opens the shortcuts listed in AdditionalTags. */
	SHIPSHORTCUTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shortcut_UnlockRequested);
	/** It opened, for good. */
	SHIPSHORTCUTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shortcut_Unlocked);
	/** The player found it, still shut. */
	SHIPSHORTCUTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shortcut_Spotted);
	/** One step of several is done (a piece of debris cleared). Magnitude = steps done. */
	SHIPSHORTCUTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shortcut_StepDone);
	/** Someone tried it from the wrong side. */
	SHIPSHORTCUTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shortcut_WrongSide);
}
