#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Survivors. Sender = the survivor's actor, Instigator = the player,
 * Name = the SurvivorId.
 *  - Event.Survivor.Met          first conversation
 *  - Event.Survivor.Answered     the survivor answered (it is at home right now)
 *  - Event.Survivor.NoAnswer     knocked or buzzed, nobody answered (away, gone or dead)
 *  - Event.Survivor.DealOffered  a deal was proposed (AdditionalTags: none; Magnitude = deal index)
 *  - Event.Survivor.DealDone     a deal was completed: AdditionalTags = Survivor.Promise.Kept or
 *                                .Broken (the player is not told: listen only for stats or logs)
 *  - Event.Survivor.DoorOpened   the survivor opened its hideout
 *  - Event.Survivor.StateChanged Magnitude = new ESurvivorState
 * Published by name for other plugins (harmless if nobody listens): Event.Knowledge.Learned
 * (reward "Teach"), Event.Intercom.Broadcast (Payload = voice, when a survivor calls the player).
 */
namespace SurvivorsTags
{
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_Met);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_Answered);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_NoAnswer);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_DealOffered);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_DealDone);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_DoorOpened);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Survivor_StateChanged);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Survivor_Promise_Kept);
	SURVIVORS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Survivor_Promise_Broken);
}
