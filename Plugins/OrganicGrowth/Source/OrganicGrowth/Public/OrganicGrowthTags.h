#pragma once

#include "NativeGameplayTags.h"

/**
 * Gameplay tags of Organic Growth. Subscribe to "Event.Growth" with child tags to get every event.
 *
 * Area events (no Sender, Name = the area tag's name, AdditionalTags = the area tag + its stage tag):
 *   Event.Growth.StageChanged   an area reached a new stage, up or down (Magnitude = new stage index,
 *                               0 None .. 4 Consumed)
 *   Event.Growth.Spread         an empty area caught the growth from a neighbour (Magnitude = level)
 *   Event.Growth.Scorched       an area was burnt back (Magnitude = level removed)
 *
 * Object events (Sender = the growth actor, Instigator = who did it, Location = the actor,
 * Name = the object's id, AdditionalTags = its area tag + the damage kind when there is one):
 *   Event.Growth.Cleared        an obstruction was cut or burnt away
 *   Event.Growth.Regrown        it grew back
 *   Event.Growth.HeartDestroyed a heart died (its area withers)
 *   Event.Growth.BreachOpened   the growth ate through a panel (AdditionalTags also hold the breach's
 *                               link tags: passages or shortcuts to open)
 *
 * Torch events (Sender = Instigator = the torch's owner):
 *   Event.Growth.Torch.Started / Event.Growth.Torch.Stopped / Event.Growth.Torch.Empty
 */
namespace OrganicGrowthTags
{
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_StageChanged);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Spread);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Scorched);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Cleared);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Regrown);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_HeartDestroyed);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_BreachOpened);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Torch_Started);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Torch_Stopped);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Growth_Torch_Empty);

	/** Stage of an area, sent with the area events. */
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Stage_None);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Stage_Spores);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Stage_Creeping);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Stage_Overgrown);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Stage_Consumed);

	/** How growth is hurt: cut (blades, axes), burn (torch, fire), blunt (clubs), pierce (bullets). */
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Damage_Cut);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Damage_Burn);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Damage_Blunt);
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Growth_Damage_Pierce);

	/** Default input of the hand torch (held). */
	ORGANICGROWTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Growth_Torch);
}
