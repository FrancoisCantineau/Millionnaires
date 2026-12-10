#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Passages (Sender = the passage actor, Instigator = who used it,
 * Name = the passage id, AdditionalTags = the passage's LinkTag when set, plus the zone).
 *  Published:
 *   - Event.Passage.Opened       a hatch / grille opened (for good when it is remembered)
 *   - Event.Passage.Sealed       a bulkhead started closing (alert)
 *   - Event.Passage.Unsealed     a bulkhead reopened (alert over, remote override, crank)
 *   - Event.Passage.Cranking     someone is cranking a sealed bulkhead open (noisy)
 *   - Event.Passage.Stuck        an elevator stopped between two floors (power lost)
 *   - Event.Passage.Ride.Started / Event.Passage.Ride.Finished  elevator rides and chute slides
 *   - Event.Passage.Crawl.Entered / Event.Passage.Crawl.Exited  a character entered / left a crawl space
 *  Listened to:
 *   - Event.Passage.OpenRequested  opens the passages whose LinkTag or id is in the event
 *                                  (AdditionalTags = link tags, Name = passage id). For quests,
 *                                  dialogues, the orchestrator, without knowing this plugin.
 */
namespace PassagesTags
{
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Opened);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Sealed);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Unsealed);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Cranking);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Stuck);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Ride_Started);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Ride_Finished);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Crawl_Entered);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_Crawl_Exited);
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Passage_OpenRequested);

	/** Default category of the item that unscrews a grille (put it as Force Tool Category of an
	 *  AccessControl lock on the hatch). */
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Tool_Screwdriver);

	/** Seal reason used by SealZone when none is given. */
	PASSAGES_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Passage_Seal_Manual);
}
