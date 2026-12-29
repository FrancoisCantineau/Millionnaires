#include "StoryArchiveTags.h"

namespace StoryArchiveTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Story_Thread, "Story.Thread", "The questions of the story (one child tag each).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Story, "Event.Story", "What the player learns of the story.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Story_FragmentFound, "Event.Story.FragmentFound", "A fragment was found (Name = fragment id, AdditionalTags = its threads).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Story_Deduced, "Event.Story.Deduced", "The player put a thread together (AdditionalTags = the thread).");
}
