#pragma once

#include "NativeGameplayTags.h"

// Published by UQuestComponent on the GameplayEventBus. Sender = owner of the quest component's
// pawn (or the component owner), Payload = UQuestDefinition, AdditionalTags = definition QuestTags,
// Name = QuestId (ObjectiveId for ObjectiveCompleted).
QUESTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Quest_Started);
QUESTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Quest_ObjectiveCompleted);
QUESTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Quest_Completed);
QUESTSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Quest_Failed);
