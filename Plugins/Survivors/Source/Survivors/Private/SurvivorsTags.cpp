#include "SurvivorsTags.h"

namespace SurvivorsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_Met, "Event.Survivor.Met", "First conversation with a survivor (Name = SurvivorId).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_Answered, "Event.Survivor.Answered", "A survivor answered: it is at home (Name = SurvivorId).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_NoAnswer, "Event.Survivor.NoAnswer", "Nobody answered at a survivor's door (Name = SurvivorId).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_DealOffered, "Event.Survivor.DealOffered", "A survivor proposed a deal (Name = SurvivorId).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_DealDone, "Event.Survivor.DealDone", "A deal was completed (promise kept or broken in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_DoorOpened, "Event.Survivor.DoorOpened", "A survivor opened its hideout.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Survivor_StateChanged, "Event.Survivor.StateChanged", "A survivor's state changed (Magnitude = state).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Survivor_Promise_Kept, "Survivor.Promise.Kept", "The survivor kept its word.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Survivor_Promise_Broken, "Survivor.Promise.Broken", "The survivor lied: fake goods, false information.");
}
