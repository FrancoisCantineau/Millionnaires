#include "MissionCampaignTags.h"

namespace MissionCampaignTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Campaign_Opened, "Event.Campaign.Opened", "The campaign opened a problem (mission tag in AdditionalTags, node in Name).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Campaign_Relapsed, "Event.Campaign.Relapsed", "A patched-up repair gave way: the same problem is back.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Campaign_Closing, "Event.Campaign.Closing", "A problem will soon be lost if nobody goes.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Campaign_LastChance, "Event.Campaign.LastChance", "The time of a problem ran out while the player was on the way: a short respite.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Campaign_Succeeded, "Event.Campaign.Succeeded", "A problem of the campaign was fixed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Campaign_Lost, "Event.Campaign.Lost", "A problem of the campaign was left too long: its lasting cost applies.");
}
