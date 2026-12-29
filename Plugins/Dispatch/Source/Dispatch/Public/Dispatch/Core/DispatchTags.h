#pragma once

#include "NativeGameplayTags.h"

/** Tags owned by the Dispatch plugin (declared natively: the plugin works without editing the tag list). */
namespace DispatchTags
{
	// Gameplay event bus (GameplayCore). Instigator = agent pawn when known; AdditionalTags = zone, resource.
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Offer_Added);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Mission_Accepted);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Mission_Completed);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Mission_Failed);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Injured);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Missing);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Dead);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Returned);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Recruited);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Found);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Panicked);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Fled);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Agent_Resting);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Supply_Low);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Supply_Out);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dispatch_Supply_Deposited);

	// Log kinds.
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Log_Radio);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Log_Alert);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Log_Report);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Log_System);

	// Mission kinds.
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Scavenge);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Repair);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Rescue);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Explore);

	// Agent conditions.
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Condition_Wounded);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Condition_Shaken);

	// Gear kinds.
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gear_Weapon);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gear_Armor);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gear_Tool);

	// Default upkeep resource when the settings list none.
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Food);
	DISPATCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Medical);
}
