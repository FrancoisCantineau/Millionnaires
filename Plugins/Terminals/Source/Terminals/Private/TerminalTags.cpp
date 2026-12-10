#include "TerminalTags.h"

namespace TerminalTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal, "Event.Terminal", "Events of the in-world terminals.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_Opened, "Event.Terminal.Opened", "Someone started using a terminal.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_Closed, "Event.Terminal.Closed", "Someone left a terminal.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_LoggedIn, "Event.Terminal.LoggedIn", "An account logged in on a terminal (Name = account id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_Unlocked, "Event.Terminal.Unlocked", "A protected folder, file or command opened (Name = lock id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_AccessDenied, "Event.Terminal.AccessDenied", "Wrong password or missing rights (Name = lock id, Magnitude = failures in a row).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_Alarm, "Event.Terminal.Alarm", "Too many wrong passwords: the terminal locks itself and rings.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_DocumentRead, "Event.Terminal.DocumentRead", "A terminal file was read for the first time (Name = document id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Terminal_Command, "Event.Terminal.Command", "A terminal command ran (AdditionalTags = command and targets, Magnitude = 1 success).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command, "Terminal.Command", "Commands a terminal entry can run.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Lock, "Terminal.Command.Lock", "Locks the linked actor (ILockableInterface).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Unlock, "Terminal.Command.Unlock", "Unlocks the linked actor (ILockableInterface).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_ToggleLock, "Terminal.Command.ToggleLock", "Locks or unlocks the linked actor (ILockableInterface).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_CallFunction, "Terminal.Command.CallFunction", "Calls a Blueprint function without parameters on the linked actor.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_PublishEvent, "Terminal.Command.PublishEvent", "Publishes the Target tag on the event bus.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Learn, "Terminal.Command.Learn", "Teaches the Target knowledge tag.");
}
