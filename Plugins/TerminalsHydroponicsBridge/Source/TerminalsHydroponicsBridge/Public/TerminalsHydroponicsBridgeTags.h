#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands about the farms:
 *   Terminal.Command.Farm                      Terminal commands about the farms.
 *   Terminal.Command.Farm.List                 List entry: every farm and its state.
 *   Terminal.Command.Farm.Info                 Levels, beds and troubles of the farm named by Link.
 *   Terminal.Command.Farm.Crops                List entry: what can be planted next in every farm.
 *   Terminal.Command.Farm.SetCrop              Plants the crop named by Link in the beds that become free.
 */
namespace TerminalsHydroponicsBridgeTags
{
	TERMINALSHYDROPONICSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Farm);
	TERMINALSHYDROPONICSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Farm_List);
	TERMINALSHYDROPONICSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Farm_Info);
	TERMINALSHYDROPONICSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Farm_Crops);
	TERMINALSHYDROPONICSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Farm_SetCrop);
}
