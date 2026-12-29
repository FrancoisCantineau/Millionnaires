#include "TerminalGuideHandler.h"

#include "GameFramework/Actor.h"
#include "OnboardingLesson.h"
#include "OnboardingSubsystem.h"
#include "TerminalsOnboardingBridgeTags.h"

UTerminalGuideHandler::UTerminalGuideHandler()
{
	Commands.AddTag(TerminalsOnboardingBridgeTags::Terminal_Command_Guide);
}

TArray<FTerminalEntry> UTerminalGuideHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(Context.Terminal);
	if (!Onboarding || !Context.Command.Command.MatchesTagExact(TerminalsOnboardingBridgeTags::Terminal_Command_Guide_List))
	{
		return Entries;
	}
	for (const UOnboardingLesson* Lesson : Onboarding->GetGuideLessons())
	{
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Lesson->Title;
		Entry.Command.Command = TerminalsOnboardingBridgeTags::Terminal_Command_Guide_Read;
		Entry.Command.Link = Lesson->LessonTag.GetTagName();
		Entry.Command.Delay = 0.f;
	}
	return Entries;
}

FTerminalCommandResult UTerminalGuideHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	const UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(Context.Terminal);
	if (!Onboarding || !Context.Command.Command.MatchesTagExact(TerminalsOnboardingBridgeTags::Terminal_Command_Guide_Read))
	{
		return FTerminalCommandResult::Fail();
	}
	for (const UOnboardingLesson* Lesson : Onboarding->GetGuideLessons())
	{
		if (Lesson->LessonTag.GetTagName() == Context.Command.Link)
		{
			return FTerminalCommandResult::Ok(Onboarding->GetGuideText(Lesson));
		}
	}
	return FTerminalCommandResult::Fail();
}
