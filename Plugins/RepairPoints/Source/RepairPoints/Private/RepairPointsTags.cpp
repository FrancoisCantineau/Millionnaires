#include "RepairPointsTags.h"

namespace RepairPointsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Started, "Event.Repair.Started", "Someone started repairing (repair, problem and zone tags in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Paused, "Event.Repair.Paused", "The repairer stopped or walked away: the progress is kept.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Done, "Event.Repair.Done", "A repair was finished.");
}
