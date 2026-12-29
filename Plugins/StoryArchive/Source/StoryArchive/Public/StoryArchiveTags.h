#pragma once

#include "NativeGameplayTags.h"

/** Bus events of the story. One tag per thread, under Story.Thread, is declared by the game. */
namespace StoryArchiveTags
{
	STORYARCHIVE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Story_Thread);
	STORYARCHIVE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Story);
	STORYARCHIVE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Story_FragmentFound);
	STORYARCHIVE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Story_Deduced);
}
