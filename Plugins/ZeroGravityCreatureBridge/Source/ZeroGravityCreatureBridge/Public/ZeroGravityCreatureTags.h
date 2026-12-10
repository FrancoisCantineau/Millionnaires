#pragma once

#include "NativeGameplayTags.h"

/** Brain state tags set by the bridge (Creature.State.*): use them in behaviours' Required / Blocked state tags. */
namespace ZeroGravityCreatureTags
{
	/** The creature is in a weightless area (floating or clinging). */
	ZEROGRAVITYCREATUREBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Weightless);

	/** The creature floats helplessly (its Zero Gravity Movement response is Float). Block Attack / Hunt with it
	 *  for creatures that are prey in zero gravity. */
	ZEROGRAVITYCREATUREBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Adrift);
}
