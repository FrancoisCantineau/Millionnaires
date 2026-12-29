#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands about the advice of the tutorial:
 *   Terminal.Command.Guide                     Terminal commands about the advice of the tutorial.
 *   Terminal.Command.Guide.List                List entry: the lessons met so far.
 *   Terminal.Command.Guide.Read                Prints the lesson named by Link.
 */
namespace TerminalsOnboardingBridgeTags
{
	TERMINALSONBOARDINGBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Guide);
	TERMINALSONBOARDINGBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Guide_List);
	TERMINALSONBOARDINGBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Guide_Read);
}
