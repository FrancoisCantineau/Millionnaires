#include "CrewRescueTags.h"

namespace CrewRescueTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_Found, "Event.Crew.Found", "First contact with a lost crewmate.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_Recruited, "Event.Crew.Recruited", "A crewmate was hired (Payload = profile).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_Arrived, "Event.Crew.Arrived", "A recruited crewmate reached the control room.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_Distress, "Event.Crew.Distress", "A lost crewmate calls for help (Payload = voice).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_Taken, "Event.Crew.Taken", "A lost crewmate is gone for this run: nobody answered its calls (Payload = profile).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Intercom_Broadcast, "Event.Intercom.Broadcast", "A voice for the ship's speakers (Payload = sound).");
}
