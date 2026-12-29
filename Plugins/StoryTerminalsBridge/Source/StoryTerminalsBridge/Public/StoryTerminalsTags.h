#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for the story (FTerminalCommand fields used in brackets):
 *   Terminal.Command.Story.Threads    use it in a List entry: the questions started, and answering those that can be
 *   Terminal.Command.Story.Thread     the page of one question: what was found, what to look for [Target = thread]
 *   Terminal.Command.Story.Deduce     puts a question together [Target = thread]
 *   Terminal.Command.Story.Timeline   use it in a List entry: every fragment found, oldest first
 *   Terminal.Command.Story.Read       reads a found fragment again [Link = fragment id]
 */
namespace StoryTerminalsTags
{
	STORYTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Story);
	STORYTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Story_Threads);
	STORYTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Story_Thread);
	STORYTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Story_Deduce);
	STORYTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Story_Timeline);
	STORYTERMINALSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Story_Read);
}
