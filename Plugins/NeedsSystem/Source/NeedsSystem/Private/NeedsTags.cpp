#include "NeedsTags.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Need_Hunger, "Need.Hunger", "Hunger need.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Need_Hunger_Hungry, "Need.Hunger.Hungry", "Hunger at or below 50%.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Need_Hunger_Famished, "Need.Hunger.Famished", "Hunger at or below 20%.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Need_Hunger_Starving, "Need.Hunger.Starving", "Hunger empty.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Need_StageChanged, "Event.Need.StageChanged", "A need (hunger...) changed stage. AdditionalTags: need tag + new stage tag; Magnitude: ratio 0..1; Name: need tag.");
