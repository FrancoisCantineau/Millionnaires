#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for Dispatch (FTerminalCommand fields used in brackets):
 *   Terminal.Command.Dispatch.Offers    use it in a List entry: the offered missions; each opens its sheet (team, gear, chance)
 *   Terminal.Command.Dispatch.Send      sends a team [Link = offer id, Function = crew ids separated by |; empty = best team]
 *   Terminal.Command.Dispatch.Teams     use it in a List entry: the teams out (choosing one calls it back)
 *   Terminal.Command.Dispatch.Recall    calls a team back [Link = mission id]
 *   Terminal.Command.Dispatch.Crew      report: every crew member, state and health
 *   Terminal.Command.Dispatch.Stores    report: resources and days left
 *   Terminal.Command.Dispatch.Request   asks for a mission bringing back Target (Resource.Food...);
 *                                       in a List entry: one line per resource of the stockpile
 *   Terminal.Command.Dispatch.Urgent    use it in a List entry: only the offers made for a problem (repairs, purges), for a main page
 *   Terminal.Command.Dispatch.Reports   use it in a List entry: the teams that came back, newest first
 *   Terminal.Command.Dispatch.Report    reads a report [Link = mission id]
 *   Terminal.Command.Dispatch.News      use it in a List entry: one line opening the page Link while a report is unread
 *   Terminal.Command.Dispatch.Deposit   in a List entry: what the player carries that the crew can use; hands it over
 *                                       [Link = item path; empty = every supply]
 *   Terminal.Command.Dispatch.Take      in a List entry: the armory pieces the player can carry; takes one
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
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Urgent);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Reports);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Report);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_News);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Deposit);
	TERMINALSDISPATCHBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Dispatch_Take);
}
