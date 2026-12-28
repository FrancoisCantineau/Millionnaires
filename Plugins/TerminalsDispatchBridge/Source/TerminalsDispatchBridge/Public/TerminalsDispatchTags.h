#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for Dispatch (FTerminalCommand fields used in brackets):
 *   Terminal.Command.Dispatch.Offers    use it in a List entry: the offered missions, each with the best team available
 *   Terminal.Command.Dispatch.Send      sends a team [Link = offer id, Function = crew ids separated by |; empty = best team]
 *   Terminal.Command.Dispatch.Teams     use it in a List entry: the teams out (choosing one calls it back)
 *   Terminal.Command.Dispatch.Recall    calls a team back [Link = mission id]
 *   Terminal.Command.Dispatch.Crew      report: every crew member, state and health
 *   Terminal.Command.Dispatch.Stores    report: resources and days left
 *   Terminal.Command.Dispatch.Request   asks for a mission bringing back Target (Resource.Food...);
 *                                       in a List entry: one line per resource of the stockpile
 */
namespace TerminalsDispatchTags
{
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Offers);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Send);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Teams);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Recall);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Crew);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Stores);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Request);
}
