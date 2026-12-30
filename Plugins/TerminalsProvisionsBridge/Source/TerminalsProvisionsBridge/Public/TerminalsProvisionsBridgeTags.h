#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands about food:
 *   Terminal.Command.Food                      Terminal commands about food.
 *   Terminal.Command.Food.Alert                List entry: one line on the main page when food is short, linked to the page named by Link.
 *   Terminal.Command.Food.Status               What is stored, how long it lasts, how the crew is.
 *   Terminal.Command.Food.Rations              List entry: the portions to choose from.
 *   Terminal.Command.Food.SetRations           Chooses the portions named by Link.
 */
namespace TerminalsProvisionsBridgeTags
{
	TERMINALSPROVISIONSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Food);
	TERMINALSPROVISIONSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Food_Alert);
	TERMINALSPROVISIONSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Food_Status);
	TERMINALSPROVISIONSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Food_Rations);
	TERMINALSPROVISIONSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Food_SetRations);
}
