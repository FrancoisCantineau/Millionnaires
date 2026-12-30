#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for the endings (FTerminalCommand fields used in brackets):
 *   Terminal.Command.Ending.Choices   use it in a List entry: where things stand, then the choices [Link = place]
 *   Terminal.Command.Ending.State     the page of the current stage
 *   Terminal.Command.Ending.Choose    chooses [Link = choice, Function = place]
 */
namespace EndingsTerminalsTags
{
	ENDINGSTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ending);
	ENDINGSTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ending_Choices);
	ENDINGSTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ending_State);
	ENDINGSTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ending_Choose);
}
