#include "PacingTags.h"

namespace PacingTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Pacing_Calm, "Event.Pacing.Calm", "Pacing: a rest begins.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Pacing_Rising, "Event.Pacing.Rising", "Pacing: things may happen again.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Pacing_Crest, "Event.Pacing.Crest", "Pacing: the moment itself.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Pacing_Nudge, "Event.Pacing.Nudge", "Pacing: nothing has happened for too long (Magnitude 1 to 3).");
}
