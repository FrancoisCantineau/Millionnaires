#include "StoryTerminalsTags.h"

namespace StoryTerminalsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Story, "Terminal.Command.Story", "Terminal commands on the story.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Story_Threads, "Terminal.Command.Story.Threads", "List entry: the questions started.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Story_Thread, "Terminal.Command.Story.Thread", "The page of the question named by Target.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Story_Deduce, "Terminal.Command.Story.Deduce", "Puts the question named by Target together.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Story_Timeline, "Terminal.Command.Story.Timeline", "List entry: every fragment found, oldest first.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Story_Read, "Terminal.Command.Story.Read", "Reads the fragment named by Link again.");
}
