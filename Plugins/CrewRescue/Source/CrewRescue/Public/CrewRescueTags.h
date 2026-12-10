#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of CrewRescue (Sender = the crewmate actor, Location = where it is).
 *  - Event.Crew.Found        first contact with a lost crewmate
 *  - Event.Crew.Recruited    hired: Payload = the crewmate's profile (e.g. a Dispatch agent
 *                            profile), AdditionalTags = its CrewTag. Dispatch adds it to the roster
 *  - Event.Crew.Arrived      a recruited crewmate reached the control room
 *  - Event.Crew.Distress     a call for help (Payload = the voice sound): speakers may relay it;
 *                            the whole line is URecruitableCrewComponent::GetLastSpokenLine on the Sender
 *  - Event.Crew.Taken        gone for this run: its calls went unanswered (Payload = profile)
 *  - Event.Intercom.Broadcast a voice for the ship's speakers (Payload = sound, Location = source)
 * Published for LootSystem: Event.Loot.InjectItem (Sender = container, Payload = the room's key).
 */
namespace CrewRescueTags
{
	CREWRESCUE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_Found);
	CREWRESCUE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_Recruited);
	CREWRESCUE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_Arrived);
	CREWRESCUE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_Distress);
	CREWRESCUE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_Taken);
	CREWRESCUE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Intercom_Broadcast);
}
