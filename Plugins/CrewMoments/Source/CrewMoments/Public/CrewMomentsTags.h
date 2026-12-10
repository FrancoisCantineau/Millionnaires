#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of CrewMoments.
 *  - Event.Morale.Moment    a moment happened (Sender = the spot, AdditionalTags = its contexts,
 *                           Magnitude = participants, Name = the member it was about, if any)
 * Sent by name (soft link): Event.Knowledge.Learned (AdditionalTags = what a scene taught), the
 * contract of AccessControl / ShipLife; also listened to, so scenes can depend on knowledge
 * learned elsewhere (a letter, a code).
 * Contexts (Moment.*): what a scene is about. Children are free (Moment.Keepsake.NadiaPhoto).
 */
namespace CrewMomentsTags
{
	CREWMOMENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Morale_Moment);
	CREWMOMENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Moment_Meal);
	CREWMOMENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Moment_Music);
	CREWMOMENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Moment_Keepsake);
	CREWMOMENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Moment_Rest);
}
