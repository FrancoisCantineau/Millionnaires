#pragma once

#include "NativeGameplayTags.h"

/**
 * Terminal commands for the shortcuts:
 *   Terminal.Command.Shortcut.List     use it in a List entry: every shortcut the player knows
 *   Terminal.Command.Shortcut.Info     where one goes and how to open it [Link = shortcut tag]
 */
namespace TerminalsShortcutsTags
{
	TERMINALSSHORTCUTSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Shortcut);
	TERMINALSSHORTCUTSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Shortcut_List);
	TERMINALSSHORTCUTSBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Terminal_Command_Shortcut_Info);
}
