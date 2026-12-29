#pragma once

#include "NativeGameplayTags.h"

/** Published on the GameplayEventBus. */
namespace ProvisionsTags
{
	/** The command chose other portions. Magnitude = share of a full ration. */
	PROVISIONS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Provisions_RationsChanged);
	/** The crew gets hungrier (stage up). Magnitude = hunger 0..1. */
	PROVISIONS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Provisions_CrewHungry);
	PROVISIONS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Provisions_CrewStarving);
	/** Everyone eats enough again. */
	PROVISIONS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Provisions_CrewFed);
	/** Stored food went bad. AdditionalTags = the resource, Magnitude = units. */
	PROVISIONS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Provisions_Spoiled);
	/** A cold store has no power any more. AdditionalTags = its zone. */
	PROVISIONS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Provisions_ColdLost);
}
