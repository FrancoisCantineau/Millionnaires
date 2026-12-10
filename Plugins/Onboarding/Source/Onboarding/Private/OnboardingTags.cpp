#include "OnboardingTags.h"

namespace OnboardingTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Lesson_Opened, "Event.Onboarding.Lesson.Opened", "A lesson starts being taught (AdditionalTags = the lesson).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Lesson_Hint, "Event.Onboarding.Lesson.Hint", "A hint step was given (AdditionalTags = the lesson, Magnitude = step).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Lesson_Learned, "Event.Onboarding.Lesson.Learned", "The player proved a lesson (Magnitude = 1 if on their own).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Lesson_Closed, "Event.Onboarding.Lesson.Closed", "The moment of a lesson passed before the player got it.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Beat_Started, "Event.Onboarding.Beat.Started", "A scenario beat starts (Name = beat id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Beat_Completed, "Event.Onboarding.Beat.Completed", "A scenario beat is over (Name = beat id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Scenario_Started, "Event.Onboarding.Scenario.Started", "A scenario starts (Name = scenario id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Scenario_Completed, "Event.Onboarding.Scenario.Completed", "A scenario is over (Name = scenario id, Magnitude = 1 if skipped).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Area_Entered, "Event.Onboarding.Area.Entered", "The player entered an onboarding volume (AdditionalTags = area).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Area_Left, "Event.Onboarding.Area.Left", "The player left an onboarding volume (AdditionalTags = area).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Onboarding_Cue, "Event.Onboarding.Cue", "A scenario cue for level scripts (Name = cue id).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Request_Onboarding_Open, "Request.Onboarding.Open", "Opens the lessons in AdditionalTags.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Request_Onboarding_Learn, "Request.Onboarding.Learn", "Marks the lessons in AdditionalTags as learned.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Request_Onboarding_StartScenario, "Request.Onboarding.StartScenario", "Starts the scenario whose id is Name.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Request_Onboarding_SkipScenario, "Request.Onboarding.SkipScenario", "Skips the running scenario.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Onboarding_Lesson, "Onboarding.Lesson", "Root of the lessons (children in the game's tag table).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Onboarding_Anchor, "Onboarding.Anchor", "Root of the anchors (things a hint can make blink).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Onboarding_Area, "Onboarding.Area", "Root of the onboarding volumes.");
}
