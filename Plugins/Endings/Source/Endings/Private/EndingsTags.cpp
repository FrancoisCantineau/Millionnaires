#include "EndingsTags.h"

namespace EndingsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Ending, "Event.Ending", "Events of the endings.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Ending_Stage, "Event.Ending.Stage", "A stage of the final decision begins (Name = stage, AdditionalTags = its tags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Ending_Chosen, "Event.Ending.Chosen", "The player chose (Name = choice, AdditionalTags = its tags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Ending_Begins, "Event.Ending.Begins", "The epilogue is about to cover the screen (Name = ending).");
}
