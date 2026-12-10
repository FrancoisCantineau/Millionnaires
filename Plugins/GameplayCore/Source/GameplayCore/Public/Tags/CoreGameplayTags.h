#pragma once
#include "NativeGameplayTags.h"

GAMEPLAYCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Request_Context_Push);
GAMEPLAYCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Request_Context_Pop);
GAMEPLAYCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Context_Challenge);
/** Published by UGameClockSubsystem (Project Settings > Game > Game Clock > Publish On Event Bus). */
GAMEPLAYCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Clock_HourChanged);
GAMEPLAYCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Clock_DayChanged);
