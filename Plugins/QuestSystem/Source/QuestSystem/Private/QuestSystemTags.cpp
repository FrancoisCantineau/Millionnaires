#include "QuestSystemTags.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Quest_Started, "Event.Quest.Started", "A quest started (Name = QuestId).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Quest_ObjectiveCompleted, "Event.Quest.ObjectiveCompleted", "A quest objective was completed (Name = ObjectiveId, Payload = quest definition).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Quest_Completed, "Event.Quest.Completed", "A quest was completed (Name = QuestId).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Quest_Failed, "Event.Quest.Failed", "A quest failed (Name = QuestId).");
