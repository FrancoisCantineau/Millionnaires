#include "TerminalStoryHandler.h"

#include "GameFramework/Actor.h"
#include "StoryArchiveAsset.h"
#include "StorySubsystem.h"
#include "StoryTerminalsTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "StoryTerminals"

namespace StoryTerminalsPrivate
{
	static FText StoryText(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	/** "J+12 08:40  Title" */
	static FText DatedTitle(const FStoryFragment& Fragment)
	{
		return Fragment.Date.IsEmpty() ? Fragment.Title : FText::Format(LOCTEXT("Dated", "{0}  {1}"), Fragment.Date, Fragment.Title);
	}

	/** What was found, what it says, what to look for. */
	static FTerminalCommandResult ThreadPage(const UStorySubsystem& Story, const FStoryThread& Thread)
	{
		TArray<FText> Lines;
		const EStoryThreadState State = Story.GetThreadState(Thread.Tag);
		if (State == EStoryThreadState::Deduced)
		{
			Lines.Add(Thread.Conclusion);
			Lines.Add(FText::GetEmpty());
		}
		Lines.Add(StoryText(TEXT("StoryTerminals.Found"), LOCTEXT("Found", "IN THE FILE:")));
		for (const FStoryFragment* Fragment : Story.GetFound(Thread.Tag))
		{
			Lines.Add(FText::Format(LOCTEXT("Item", "- {0}"), DatedTitle(*Fragment)));
		}
		if (State != EStoryThreadState::Deduced)
		{
			Lines.Add(FText::GetEmpty());
			const TArray<const FStoryFragment*> Leads = Story.GetLeads(Thread.Tag);
			if (Leads.Num() > 0)
			{
				Lines.Add(StoryText(TEXT("StoryTerminals.Leads"), LOCTEXT("Leads", "TO LOOK FOR:")));
				for (const FStoryFragment* Lead : Leads)
				{
					Lines.Add(FText::Format(LOCTEXT("Item", "- {0}"), Lead->Lead));
				}
			}
			else if (State != EStoryThreadState::Ready)
			{
				Lines.Add(StoryText(TEXT("StoryTerminals.NoLead"), LOCTEXT("NoLead", "NO LEAD YET. KEEP LOOKING.")));
			}
			if (State == EStoryThreadState::Ready)
			{
				Lines.Add(FText::GetEmpty());
				Lines.Add(StoryText(TEXT("StoryTerminals.CanDeduce"), LOCTEXT("CanDeduce", "THERE IS ENOUGH HERE TO ANSWER.")));
			}
		}
		FTerminalDocument Page;
		Page.Title = Thread.Question.IsEmpty() ? Thread.Title : Thread.Question;
		Page.Body = FText::Join(FText::FromString(TEXT("\n")), Lines);
		return FTerminalCommandResult::Open(Page);
	}
}

UTerminalStoryHandler::UTerminalStoryHandler()
{
	Commands.AddTag(StoryTerminalsTags::Terminal_Command_Story);
}

TArray<FTerminalEntry> UTerminalStoryHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	using namespace StoryTerminalsPrivate;
	TArray<FTerminalEntry> Entries;
	const UStorySubsystem* Story = UStorySubsystem::Get(Context.Terminal);
	const UStoryArchiveAsset* Archive = Story ? Story->GetArchive() : nullptr;
	if (!Archive)
	{
		return Entries;
	}

	if (Context.Command.Command.MatchesTagExact(StoryTerminalsTags::Terminal_Command_Story_Timeline))
	{
		for (const FStoryFragment* Fragment : Story->GetFound())
		{
			FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Kind = ETerminalEntryKind::Command;
			Entry.Label = DatedTitle(*Fragment);
			Entry.Command.Command = StoryTerminalsTags::Terminal_Command_Story_Read;
			Entry.Command.Link = Fragment->Id;
			Entry.Command.bShowStatus = false;
			Entry.Command.Delay = 0.f;
		}
		return Entries;
	}

	for (const FStoryThread& Thread : Archive->Threads)
	{
		const EStoryThreadState State = Story->GetThreadState(Thread.Tag);
		if (State == EStoryThreadState::Unknown)
		{
			continue;
		}
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Thread.Title;
		Entry.Command.Command = StoryTerminalsTags::Terminal_Command_Story_Thread;
		Entry.Command.Target = Thread.Tag;
		Entry.Command.Delay = 0.f;
		if (State == EStoryThreadState::Ready)
		{
			FTerminalEntry& Deduce = Entries.AddDefaulted_GetRef();
			Deduce.Kind = ETerminalEntryKind::Command;
			Deduce.Label = StoryText(TEXT("StoryTerminals.Deduce"), LOCTEXT("Deduce", "  Put it together"));
			Deduce.Command.Command = StoryTerminalsTags::Terminal_Command_Story_Deduce;
			Deduce.Command.Target = Thread.Tag;
			Deduce.Command.bShowStatus = false;
			Deduce.Confirm = FText::Format(StoryText(TEXT("StoryTerminals.ConfirmDeduce"),
				LOCTEXT("ConfirmDeduce", "{0}\n\nPUT THE PIECES TOGETHER?")), Thread.Question);
		}
	}
	return Entries;
}

FTerminalCommandResult UTerminalStoryHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	using namespace StoryTerminalsPrivate;
	UStorySubsystem* Story = UStorySubsystem::Get(Context.Terminal);
	const UStoryArchiveAsset* Archive = Story ? Story->GetArchive() : nullptr;
	if (!Archive)
	{
		return FTerminalCommandResult::Fail();
	}
	const FGameplayTag& Command = Context.Command.Command;

	if (Command.MatchesTagExact(StoryTerminalsTags::Terminal_Command_Story_Read))
	{
		const FStoryFragment* Fragment = Story->HasFragment(Context.Command.Link) ? Archive->FindFragment(Context.Command.Link) : nullptr;
		if (!Fragment)
		{
			return FTerminalCommandResult::Fail();
		}
		FTerminalDocument Page;
		Page.Title = Fragment->Title;
		Page.From = Fragment->Author;
		Page.Date = Fragment->Date;
		Page.Body = Fragment->Body;
		return FTerminalCommandResult::Open(Page);
	}

	const FStoryThread* Thread = Archive->FindThread(Context.Command.Target);
	if (Thread && Command.MatchesTagExact(StoryTerminalsTags::Terminal_Command_Story_Deduce))
	{
		if (!Story->Deduce(Thread->Tag, Context.User))
		{
			return FTerminalCommandResult::Fail(StoryText(TEXT("StoryTerminals.Missing"), LOCTEXT("Missing", "SOMETHING IS STILL MISSING.")));
		}
		return ThreadPage(*Story, *Thread);
	}
	if (Thread && Story->GetThreadState(Thread->Tag) != EStoryThreadState::Unknown)
	{
		return ThreadPage(*Story, *Thread);
	}
	// Threads or Timeline used as plain commands.
	return FTerminalCommandResult::Ok(FText::Format(StoryText(TEXT("StoryTerminals.Summary"),
		LOCTEXT("Summary", "{0} PIECES IN THE FILE.")), FText::AsNumber(Story->GetFound().Num())));
}

FTerminalCommandStatus UTerminalStoryHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	using namespace StoryTerminalsPrivate;
	const UStorySubsystem* Story = UStorySubsystem::Get(Context.Terminal);
	const UStoryArchiveAsset* Archive = Story ? Story->GetArchive() : nullptr;
	if (!Archive)
	{
		return FTerminalCommandStatus();
	}
	if (Context.Command.Command.MatchesTagExact(StoryTerminalsTags::Terminal_Command_Story_Thread))
	{
		switch (Story->GetThreadState(Context.Command.Target))
		{
		case EStoryThreadState::Deduced:
			return FTerminalCommandStatus::Make(StoryText(TEXT("StoryTerminals.Status.Deduced"), LOCTEXT("StatusDeduced", "UNDERSTOOD")));
		case EStoryThreadState::Ready:
			return FTerminalCommandStatus::Make(StoryText(TEXT("StoryTerminals.Status.Ready"), LOCTEXT("StatusReady", "READY")), true);
		case EStoryThreadState::Open:
			return FTerminalCommandStatus::Make(FText::Format(StoryText(TEXT("StoryTerminals.Status.Open"), LOCTEXT("StatusOpen", "{0} FOUND")),
				FText::AsNumber(Story->GetThreadFound(Context.Command.Target))));
		default:
			return FTerminalCommandStatus();
		}
	}
	// The line that leads here: only when there is something to do.
	for (const FStoryThread& Thread : Archive->Threads)
	{
		if (Story->GetThreadState(Thread.Tag) == EStoryThreadState::Ready)
		{
			return FTerminalCommandStatus::Make(StoryText(TEXT("StoryTerminals.Status.Ready"), LOCTEXT("StatusReady", "READY")), true);
		}
	}
	return FTerminalCommandStatus();
}

#undef LOCTEXT_NAMESPACE
