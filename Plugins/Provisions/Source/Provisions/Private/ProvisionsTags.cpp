#include "ProvisionsTags.h"

namespace ProvisionsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Provisions_RationsChanged, "Event.Provisions.RationsChanged", "Other portions. Magnitude: share of a full ration.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Provisions_CrewHungry, "Event.Provisions.CrewHungry", "The crew does not eat enough. Magnitude: hunger 0..1.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Provisions_CrewStarving, "Event.Provisions.CrewStarving", "The crew is starving. Magnitude: hunger 0..1.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Provisions_CrewFed, "Event.Provisions.CrewFed", "The crew eats enough again.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Provisions_Spoiled, "Event.Provisions.Spoiled", "Stored food went bad. AdditionalTags: resource; Magnitude: units.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Provisions_ColdLost, "Event.Provisions.ColdLost", "A cold store has no power. AdditionalTags: zone.");
}
