#include "ShipMissionTags.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Started, "Event.Mission.Started", "A mission was chosen; the timer starts when the player leaves the start area.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_TimerStarted, "Event.Mission.TimerStarted", "The player left the start area: the mission timer runs.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_ObjectiveCompleted, "Event.Mission.ObjectiveCompleted", "An objective of the active mission was completed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Returning, "Event.Mission.Returning", "All objectives done: return to the control room.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_TimeWarning, "Event.Mission.TimeWarning", "Little time left.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Succeeded, "Event.Mission.Succeeded", "Back in the control room in time.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Failed, "Event.Mission.Failed", "The timer ran out.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Aborted, "Event.Mission.Aborted", "The mission was cancelled.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Cue, "Event.Mission.Cue", "A mission cue fired (voice line, power cut...).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Area_ControlRoom, "Area.ControlRoom", "The control room: start and return point of missions.");
