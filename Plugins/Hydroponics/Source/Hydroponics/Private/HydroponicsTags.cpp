#include "HydroponicsTags.h"

namespace HydroponicsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hydroponics_Started, "Event.Hydroponics.Started", "A farm was restarted. AdditionalTags: zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hydroponics_Ripe, "Event.Hydroponics.Ripe", "A bed is ready to harvest. AdditionalTags: zone; Name: crop; Magnitude: units.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hydroponics_Harvested, "Event.Hydroponics.Harvested", "Somebody harvested a bed. AdditionalTags: zone; Name: crop; Magnitude: units.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hydroponics_BedLost, "Event.Hydroponics.BedLost", "The crops of a bed died. AdditionalTags: zone; Name: crop.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hydroponics_Trouble, "Event.Hydroponics.Trouble", "A running farm misses something. AdditionalTags: zone + Hydroponics.Trouble.*.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hydroponics_Tended, "Event.Hydroponics.Tended", "Somebody fed or cleaned a farm. AdditionalTags: zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hydroponics_Trouble_Water, "Hydroponics.Trouble.Water", "The tank is nearly empty.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hydroponics_Trouble_Light, "Hydroponics.Trouble.Light", "No power for the grow lights.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hydroponics_Trouble_Nutrients, "Hydroponics.Trouble.Nutrients", "The nutrients run out.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hydroponics_Trouble_Infestation, "Hydroponics.Trouble.Infestation", "Something else grows in the beds.");
}
