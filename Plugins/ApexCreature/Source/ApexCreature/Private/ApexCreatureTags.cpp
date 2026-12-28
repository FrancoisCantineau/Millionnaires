#include "ApexCreatureTags.h"

namespace ApexCreatureTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Stirring, "Event.Apex.Stirring", "The apex creature woke up somewhere.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Moved, "Event.Apex.Moved", "The apex creature changed zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Near, "Event.Apex.Near", "The apex creature is in the player's zone (omens).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Manifested, "Event.Apex.Manifested", "The apex creature took a body.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Drank, "Event.Apex.Drank", "The apex creature emptied a source.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Touched, "Event.Apex.Touched", "The apex creature caught the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_ZoneDrained, "Event.Apex.ZoneDrained", "The apex creature left a zone after feeding on it.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Apex_Left, "Event.Apex.Left", "The apex creature's visit is over.");
}
