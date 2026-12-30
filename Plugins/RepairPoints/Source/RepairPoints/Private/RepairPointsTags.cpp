#include "RepairPointsTags.h"

namespace RepairPointsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Started, "Event.Repair.Started", "Someone started repairing (repair, problem and zone tags in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Paused, "Event.Repair.Paused", "The repairer stopped or walked away: the progress is kept.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Done, "Event.Repair.Done", "A repair was finished.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Makeshift, "Event.Repair.Makeshift", "A repair was patched up without its parts: it will not last (comes with Event.Repair.Done).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Held, "Event.Repair.Held", "One point of a hold group holds; the others must hold too before it slips.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Repair_Slipped, "Event.Repair.Slipped", "A held point slipped back: to do again.");
}
