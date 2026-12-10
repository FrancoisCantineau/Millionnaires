#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for the ship (FTerminalCommand fields used in brackets):
 *   Terminal.Command.Ship.Power.Cut       cuts the power of a zone [Target = zone, Floor]
 *   Terminal.Command.Ship.Power.Restore   gives it back, only if a terminal cut it (a real failure needs a repair on site)
 *   Terminal.Command.Ship.Power.Toggle    cut <-> restore
 *   Terminal.Command.Ship.Power.Reroute   powers Target by cutting TargetB (the price); restoring TargetB later cuts Target again
 *   Terminal.Command.Ship.Door.Open       opens the linked AShipDoor [Link]
 *   Terminal.Command.Ship.Door.Close      closes it
 *   Terminal.Command.Ship.Incidents       lists the active incidents (report, no change)
 */
namespace TerminalsShipWorldTags
{
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Power);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Power_Cut);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Power_Restore);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Power_Toggle);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Power_Reroute);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Door);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Door_Open);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Door_Close);
	TERMINALSSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Ship_Incidents);
}
