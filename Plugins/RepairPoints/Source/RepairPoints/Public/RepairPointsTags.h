#pragma once

#include "NativeGameplayTags.h"

/**
 * Events published on the GameplayEventBus by repair points. AdditionalTags = the point's RepairTag,
 * ProblemTag and Zone; Sender = its actor; Instigator = who repairs; Magnitude = progress 0..1.
 */
namespace RepairPointsTags
{
	REPAIRPOINTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Repair_Started);
	REPAIRPOINTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Repair_Paused);
	REPAIRPOINTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Repair_Done);
	/** Along with Event.Repair.Done: patched up without the parts, it will not last. */
	REPAIRPOINTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Repair_Makeshift);
	/** One point of a hold group holds, for a while. */
	REPAIRPOINTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Repair_Held);
	/** It held too long alone: to do again. */
	REPAIRPOINTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Repair_Slipped);
}
