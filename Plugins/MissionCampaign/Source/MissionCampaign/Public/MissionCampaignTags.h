#pragma once

#include "NativeGameplayTags.h"

/** Events published on the GameplayEventBus by the campaign. AdditionalTags = the mission's tag,
 *  Name = the node, Magnitude = how many times this node opened. */
namespace MissionCampaignTags
{
	MISSIONCAMPAIGN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Campaign_Opened);
	MISSIONCAMPAIGN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Campaign_Relapsed);
	MISSIONCAMPAIGN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Campaign_Closing);
	MISSIONCAMPAIGN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Campaign_LastChance);
	MISSIONCAMPAIGN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Campaign_Succeeded);
	MISSIONCAMPAIGN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Campaign_Lost);
}
