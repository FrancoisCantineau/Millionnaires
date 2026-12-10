#include "PassagesTags.h"

namespace PassagesTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Opened, "Event.Passage.Opened", "A hatch or grille opened (Name = passage id, link tag in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Sealed, "Event.Passage.Sealed", "A bulkhead started closing.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Unsealed, "Event.Passage.Unsealed", "A bulkhead reopened.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Cranking, "Event.Passage.Cranking", "Someone is cranking a sealed bulkhead open (noisy).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Stuck, "Event.Passage.Stuck", "An elevator stopped between two floors.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Ride_Started, "Event.Passage.Ride.Started", "An elevator ride or a chute slide started.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Ride_Finished, "Event.Passage.Ride.Finished", "An elevator ride or a chute slide ended.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Crawl_Entered, "Event.Passage.Crawl.Entered", "A character entered a crawl space.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_Crawl_Exited, "Event.Passage.Crawl.Exited", "A character left a crawl space.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Passage_OpenRequested, "Event.Passage.OpenRequested", "Opens the passages named in the event (link tags in AdditionalTags, or Name = passage id).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Tool_Screwdriver, "Item.Tool.Screwdriver", "A tool that unscrews grilles and panels.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Passage_Seal_Manual, "Passage.Seal.Manual", "A bulkhead sealed by hand (script, console, control panel).");
}
