#pragma once

#include "NativeGameplayTags.h"

/**
 * Bus events of the endings. The tags of the stages and of the choices are declared by the game.
 *   Event.Ending.Stage    a stage with tags begins (Name = stage, AdditionalTags = its tags)
 *   Event.Ending.Chosen   the player chose (Name = choice, AdditionalTags = its tags)
 *   Event.Ending.Begins   the epilogue is about to cover the screen (Name = ending, Instigator = the player): whatever holds the keyboard lets go
 */
namespace EndingsTags
{
	ENDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Ending);
	ENDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Ending_Stage);
	ENDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Ending_Chosen);
	ENDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Ending_Begins);
}
