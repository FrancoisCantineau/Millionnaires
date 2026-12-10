#include "TerminalsShipWorldTags.h"

namespace TerminalsShipWorldTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Power, "Terminal.Command.Ship.Power", "Terminal commands on the power of a ship zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Power_Cut, "Terminal.Command.Ship.Power.Cut", "Cuts the power of Target (zone) on Floor.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Power_Restore, "Terminal.Command.Ship.Power.Restore", "Restores the power of Target if a terminal cut it.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Power_Toggle, "Terminal.Command.Ship.Power.Toggle", "Cuts or restores the power of Target.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Power_Reroute, "Terminal.Command.Ship.Power.Reroute", "Powers Target by cutting TargetB.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Door, "Terminal.Command.Ship.Door", "Terminal commands on a linked ship door.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Door_Open, "Terminal.Command.Ship.Door.Open", "Opens the linked ship door.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Door_Close, "Terminal.Command.Ship.Door.Close", "Closes the linked ship door.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Ship_Incidents, "Terminal.Command.Ship.Incidents", "Lists the active ship incidents.");
}
