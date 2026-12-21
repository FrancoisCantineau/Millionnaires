#pragma once

#include "NativeGameplayTags.h"

/** Brain state tags set by the bridge (Creature.State.*): use them in behaviours' Required / Blocked state tags. */
namespace TraversalMovesCreatureTags
{
	/** The creature's target climbs, hangs from a ledge or is on a ladder: its hands are busy. */
	TRAVERSALMOVESCREATUREBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_PreyClimbing);

	/** The creature's target lies down (hiding under something, crawling). */
	TRAVERSALMOVESCREATUREBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_PreyProne);
}
