#pragma once

#include "NativeGameplayTags.h"

/**
 * Tags of the Terminals plugin.
 *
 * Event bus events (Sender = the terminal actor, Instigator = the user, Name = the terminal id
 * unless said otherwise). Subscribe to "Event.Terminal" with child tags to get them all:
 *   Event.Terminal.Opened         someone started using a terminal
 *   Event.Terminal.Closed         they left it
 *   Event.Terminal.LoggedIn       an account logged in (AdditionalTags = its rights, Name = account id)
 *   Event.Terminal.Unlocked       a password-protected folder / file / command opened (Name = lock id)
 *   Event.Terminal.AccessDenied   wrong password or missing rights (Name = lock id, Magnitude = failed attempts in a row)
 *   Event.Terminal.Alarm          too many wrong passwords: the terminal locks itself and rings (heard by the AI)
 *   Event.Terminal.DocumentRead   a file was opened for the first time (Name = document id, AdditionalTags = what it teaches)
 *   Event.Terminal.Command        a command ran (Name = link, AdditionalTags = command + target tags,
 *                                 Magnitude = 1 success / 0 failure). Also the way to react to a command
 *                                 that no handler knows (quests, orchestrator, Blueprint).
 *
 * Built-in commands (Terminal.Command.*): see UTerminalSubsystem and the plugin README.
 */
namespace TerminalTags
{
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_Opened);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_Closed);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_LoggedIn);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_Unlocked);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_AccessDenied);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_Alarm);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_DocumentRead);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Terminal_Command);

	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Lock);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Unlock);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_ToggleLock);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_CallFunction);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_PublishEvent);
	TERMINALS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Learn);
}
