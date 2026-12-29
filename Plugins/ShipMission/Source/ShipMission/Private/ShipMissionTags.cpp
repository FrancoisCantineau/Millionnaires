#include "ShipMissionTags.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Started, "Event.Mission.Started", "A problem appeared: the mission ship clock runs.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_LeftStartArea, "Event.Mission.LeftStartArea", "The player left the control room for the mission.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_ObjectiveCompleted, "Event.Mission.ObjectiveCompleted", "An objective of the active mission was completed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Returning, "Event.Mission.Returning", "All objectives done: return to the control room.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_PressureRaised, "Event.Mission.PressureRaised", "An escalation step made the situation worse.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Succeeded, "Event.Mission.Succeeded", "Back in the control room with the objectives done.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Failed, "Event.Mission.Failed", "The game declared the mission lost.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Aborted, "Event.Mission.Aborted", "The mission was cancelled.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Cue, "Event.Mission.Cue", "A mission cue fired (voice line, power cut...).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Area_ControlRoom, "Area.ControlRoom", "The control room: start and return point of missions.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Offered, "Event.Mission.Offered", "A mission was put on the dashboard (definition in Payload).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Lost, "Event.Mission.Lost", "A mission waiting on the dashboard was lost: nobody went in time (definition in Payload).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Mission_Reward, "Event.Mission.Reward", "Mission success reward: money in Magnitude, reward tags in AdditionalTags.");
