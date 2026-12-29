#pragma once

#include "NativeGameplayTags.h"

/**
 * Published on the GameplayEventBus. AdditionalTags = the zone (and Hydroponics.Trouble.* for
 * Trouble), Name = the crop, Magnitude = units (Ripe, Harvested, BedLost).
 */
namespace HydroponicsTags
{
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hydroponics_Started);
	/** The crops of a bed are ready. */
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hydroponics_Ripe);
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hydroponics_Harvested);
	/** A bed died, or withered before anyone picked it. */
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hydroponics_BedLost);
	/** A running farm starts to miss something. Once, until it is fixed. */
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hydroponics_Trouble);
	/** Somebody fed or cleaned it. */
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hydroponics_Tended);

	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hydroponics_Trouble_Water);
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hydroponics_Trouble_Light);
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hydroponics_Trouble_Nutrients);
	HYDROPONICS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hydroponics_Trouble_Infestation);
}
