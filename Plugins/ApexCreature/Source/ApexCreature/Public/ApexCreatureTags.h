#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Apex Creature. Sender = its pawn when it has a body, else null.
 * AdditionalTags = the zone it is in. Subscribe to "Event.Apex" with child tags for all.
 *  - Event.Apex.Stirring     it woke up somewhere (a visit starts)
 *  - Event.Apex.Moved        it changed zone (AdditionalTags = the new zone)
 *  - Event.Apex.Near         it is in the player's zone, not visible yet (omens start)
 *  - Event.Apex.Manifested   it took a body
 *  - Event.Apex.Drank        it emptied a source (Location, Magnitude = share of its hunger)
 *  - Event.Apex.Touched      it caught the player (Instigator = the player)
 *  - Event.Apex.ZoneDrained  it left a zone after feeding on it
 *  - Event.Apex.Left         the visit is over (Name = Sated, Repelled, Starved or Bored)
 */
namespace ApexCreatureTags
{
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Stirring);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Moved);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Near);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Manifested);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Drank);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Touched);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_ZoneDrained);
	APEXCREATURE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Apex_Left);
}
