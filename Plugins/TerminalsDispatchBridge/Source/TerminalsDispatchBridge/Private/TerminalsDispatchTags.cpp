#include "TerminalsDispatchTags.h"

namespace TerminalsDispatchTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch, "Terminal.Command.Dispatch", "Terminal commands on the crew missions (Dispatch).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Offers, "Terminal.Command.Dispatch.Offers", "List entry: the crew missions offered.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Send, "Terminal.Command.Dispatch.Send", "Sends a team on the offer named by Link.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Teams, "Terminal.Command.Dispatch.Teams", "List entry: the teams out.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Recall, "Terminal.Command.Dispatch.Recall", "Calls back the team of the mission named by Link.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Crew, "Terminal.Command.Dispatch.Crew", "State of every crew member.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Stores, "Terminal.Command.Dispatch.Stores", "Resources in store and days left.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Dispatch_Request, "Terminal.Command.Dispatch.Request", "Asks for a mission bringing back Target.");
}
