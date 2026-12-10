#pragma once

#include "NativeGameplayTags.h"

/** Hunger tags, native so presets and bridges can use them in constructors. */
NEEDSSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Need_Hunger);
NEEDSSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Need_Hunger_Hungry);
NEEDSSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Need_Hunger_Famished);
NEEDSSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Need_Hunger_Starving);
/** Published by every need when it changes stage. */
NEEDSSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Need_StageChanged);
