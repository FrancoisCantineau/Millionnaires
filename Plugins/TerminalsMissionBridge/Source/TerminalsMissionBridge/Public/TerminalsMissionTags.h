#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for the missions (FTerminalCommand fields used in brackets):
 *   Terminal.Command.Mission.List     use it in a List entry: the running mission, then the ones waiting
 *   Terminal.Command.Mission.Take     takes a waiting mission [Link = mission asset name]
 *   Terminal.Command.Mission.Drop     puts the running mission back on the board (its clock keeps running)
 *   Terminal.Command.Mission.Report   objectives and time of the running mission
 */
namespace TerminalsMissionTags
{
	TERMINALSMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Mission);
	TERMINALSMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Mission_List);
	TERMINALSMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Mission_Take);
	TERMINALSMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Mission_Drop);
	TERMINALSMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Mission_Report);
}
