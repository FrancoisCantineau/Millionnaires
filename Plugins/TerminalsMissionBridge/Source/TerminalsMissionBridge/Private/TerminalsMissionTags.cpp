#include "TerminalsMissionTags.h"

namespace TerminalsMissionTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Mission, "Terminal.Command.Mission", "Terminal commands on the ship missions.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Mission_List, "Terminal.Command.Mission.List", "List entry: the running mission and the ones waiting.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Mission_Take, "Terminal.Command.Mission.Take", "Takes the waiting mission named by Link.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Mission_Drop, "Terminal.Command.Mission.Drop", "Puts the running mission back on the board.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Mission_Report, "Terminal.Command.Mission.Report", "Objectives and time of the running mission.");
}
