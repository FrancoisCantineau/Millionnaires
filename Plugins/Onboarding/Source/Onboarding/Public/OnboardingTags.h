#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Onboarding.
 *
 * Published (Sender = the player pawn when known):
 *  - Event.Onboarding.Lesson.Opened     a lesson starts being taught (AdditionalTags = the lesson, Name = its tag name)
 *  - Event.Onboarding.Lesson.Hint       a hint step was given (AdditionalTags = the lesson, Magnitude = step index)
 *  - Event.Onboarding.Lesson.Learned    the player proved it (AdditionalTags = the lesson, Magnitude = 1 if
 *                                       learned on their own, before any hint)
 *  - Event.Onboarding.Lesson.Closed     the moment passed before the player got it (back to dormant)
 *  - Event.Onboarding.Beat.Started / Completed   scenario beats (Name = beat id): a level script or an
 *                                       orchestrator event can start the mission, open a door...
 *  - Event.Onboarding.Scenario.Started / Completed (Name = scenario id, Magnitude = 1 if skipped)
 *  - Event.Onboarding.Area.Entered / Left  from AOnboardingVolume (AdditionalTags = the area)
 *  - Event.Onboarding.Cue                 a scenario cue for level scripts (Name = cue id), sent by a
 *                                       Publish Event action; mark it Run When Skipped when the world
 *                                       needs it (start the first mission) even if the player skips
 *
 * Listened to (so an orchestrator event or a Blueprint can drive it without depending on it):
 *  - Request.Onboarding.Open            opens the lessons in AdditionalTags
 *  - Request.Onboarding.Learn           marks the lessons in AdditionalTags as learned
 *  - Request.Onboarding.StartScenario   Name = scenario id
 *  - Request.Onboarding.SkipScenario
 *
 * Roots for data: Onboarding.Lesson.*, Onboarding.Anchor.*, Onboarding.Area.* (children are the
 * game's, in DefaultGameplayTags.ini).
 */
namespace OnboardingTags
{
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Lesson_Opened);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Lesson_Hint);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Lesson_Learned);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Lesson_Closed);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Beat_Started);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Beat_Completed);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Scenario_Started);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Scenario_Completed);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Area_Entered);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Area_Left);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Onboarding_Cue);

	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Request_Onboarding_Open);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Request_Onboarding_Learn);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Request_Onboarding_StartScenario);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Request_Onboarding_SkipScenario);

	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Onboarding_Lesson);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Onboarding_Anchor);
	ONBOARDING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Onboarding_Area);
}
