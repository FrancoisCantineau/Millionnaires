#pragma once

#include "NativeGameplayTags.h"

/** Events published on the GameplayEventBus by UMissionRunSubsystem. Subscribe to "Event.Mission"
 *  with bIncludeChildTags to receive them all. The mission tag is in FEventContext::AdditionalTags. */
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Started);        // the problem appeared: the ship clock runs
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_LeftStartArea);  // player left the start area
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_ObjectiveCompleted); // objective tag also in AdditionalTags
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Returning);      // all objectives done, go back
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_PressureRaised); // an escalation cue raised the pressure level
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Succeeded);
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Failed);         // declared by the game (FailMission)
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Aborted);
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Cue);            // a cue fired; its CueTag is in AdditionalTags
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Offered);        // put on the dashboard; the definition is the Payload
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Reward);         // success reward: money in Magnitude, reward tags in AdditionalTags

SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Mission_Lost);           // a mission waiting on the dashboard was lost; the definition is the Payload

/** Default area tag of the control room (start and return point of every mission). */
SHIPMISSION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Area_ControlRoom);
