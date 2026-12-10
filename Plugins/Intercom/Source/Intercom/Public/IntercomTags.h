#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Intercom. Sender = the calling station, Location = its position,
 * Name = the caller id, Magnitude = the call id (UIntercomSubsystem::GetCall), Payload = the
 * request's Payload (the actor behind the call, if any). The bus never tells an impostor apart:
 * a bridge that needs it asks the subsystem (FIntercomCall::IsImpostor).
 *  - Event.Intercom.Call.Incoming   a call starts ringing at the consoles (also each new attempt)
 *  - Event.Intercom.Call.Answered   the player picked up
 *  - Event.Intercom.Call.Question   the player asked (AdditionalTags = the question)
 *  - Event.Intercom.Call.Ended      the call is over (hung up by either side)
 *  - Event.Intercom.Call.Missed     nobody answered any attempt
 * Questions (Intercom.Question.*): the defaults the console offers when the settings list none.
 */
namespace IntercomTags
{
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Intercom_Call_Incoming);
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Intercom_Call_Answered);
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Intercom_Call_Question);
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Intercom_Call_Ended);
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Intercom_Call_Missed);

	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Question_Where);
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Question_Who);
	INTERCOM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Question_Personal);
}
