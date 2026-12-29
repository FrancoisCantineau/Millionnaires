#include "TerminalMissionHandler.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "TerminalsMissionTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsMission"

namespace TerminalsMissionPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static UMissionRunSubsystem* GetMissions(const FTerminalCommandContext& Context)
	{
		const UWorld* World = Context.Terminal ? Context.Terminal->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	}

	/** "FOR 12 MIN": how long the problem has been there. It only counts up. */
	static FText Since(const UMissionRunSubsystem& Missions, const UMissionDefinition* Mission)
	{
		const int32 Minutes = FMath::FloorToInt(Missions.GetTimeSinceProblem(Mission) / 60.f);
		return Minutes < 1
			? Txt(TEXT("TerminalsMission.JustNow"), LOCTEXT("JustNow", "JUST NOW"))
			: FText::Format(Txt(TEXT("TerminalsMission.Since"), LOCTEXT("Since", "FOR {0} MIN")), FText::AsNumber(Minutes));
	}

	/** "FOR 12 MIN - LESS THAN 5 MIN": the age of the problem, then what other systems say of it. */
	static FText Status(const UMissionRunSubsystem& Missions, const UMissionDefinition* Mission)
	{
		FText Line = Since(Missions, Mission);
		for (const FMissionNote& Note : Missions.GetMissionNotes(Mission))
		{
			if (!Note.Status.IsEmpty())
			{
				Line = FText::Format(LOCTEXT("StatusJoin", "{0} - {1}"), Line, Note.Status);
			}
		}
		return Line;
	}

	/** What it costs to wait, the parts to bring, where to find them... */
	static TArray<FText> NoteLines(const UMissionRunSubsystem& Missions, const UMissionDefinition* Mission)
	{
		TArray<FText> Lines;
		for (const FMissionNote& Note : Missions.GetMissionNotes(Mission))
		{
			Lines.Append(Note.Lines);
		}
		return Lines;
	}

	static UMissionDefinition* FindOffered(const UMissionRunSubsystem& Missions, FName AssetName)
	{
		for (UMissionDefinition* Mission : Missions.GetOfferedMissions())
		{
			if (Mission && Mission->GetFName() == AssetName)
			{
				return Mission;
			}
		}
		return nullptr;
	}
}

using namespace TerminalsMissionPrivate;

UTerminalMissionHandler::UTerminalMissionHandler()
{
	Commands.AddTag(TerminalsMissionTags::Terminal_Command_Mission);
}

TArray<FTerminalEntry> UTerminalMissionHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UMissionRunSubsystem* Missions = GetMissions(Context);
	if (!Missions)
	{
		return Entries;
	}
	if (const UMissionDefinition* Running = Missions->IsMissionRunning() ? Missions->GetActiveMission() : nullptr)
	{
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = FText::Format(Txt(TEXT("TerminalsMission.Running"), LOCTEXT("Running", "> {0}")), Running->Title);
		Entry.Command.Command = TerminalsMissionTags::Terminal_Command_Mission_Report;
		Entry.Command.Delay = 0.f;

		// Came back without finishing, or something worse turned up: it can wait on the board.
		if (Missions->GetState() == EMissionRunState::Ready || Missions->GetState() == EMissionRunState::Outbound)
		{
			FTerminalEntry& Drop = Entries.AddDefaulted_GetRef();
			Drop.Kind = ETerminalEntryKind::Command;
			Drop.Label = Txt(TEXT("TerminalsMission.Drop"), LOCTEXT("Drop", "  Put it off"));
			Drop.Command.Command = TerminalsMissionTags::Terminal_Command_Mission_Drop;
			Drop.Command.bShowStatus = false;
			Drop.Confirm = FText::Format(Txt(TEXT("TerminalsMission.ConfirmDrop"),
				LOCTEXT("ConfirmDrop", "{0}\n\nPUT IT BACK ON THE BOARD? THE PROBLEM WILL NOT WAIT.")), Running->Title);
		}
	}
	for (const UMissionDefinition* Mission : Missions->GetOfferedMissions())
	{
		if (!Mission)
		{
			continue;
		}
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Mission->Title;
		Entry.Command.Command = TerminalsMissionTags::Terminal_Command_Mission_Take;
		Entry.Command.Link = Mission->GetFName();
		TArray<FText> Text = { Mission->Briefing.IsEmpty() ? Mission->Title : Mission->Briefing };
		Text.Append(NoteLines(*Missions, Mission));
		Entry.Confirm = FText::Format(Txt(TEXT("TerminalsMission.Confirm"), LOCTEXT("Confirm", "{0}\n\nTAKE THIS MISSION?")),
			FText::Join(FText::FromString(TEXT("\n")), Text));
	}
	return Entries;
}

FTerminalCommandResult UTerminalMissionHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UMissionRunSubsystem* Missions = GetMissions(Context);
	if (!Missions)
	{
		return FTerminalCommandResult::Fail();
	}

	if (Context.Command.Command.MatchesTagExact(TerminalsMissionTags::Terminal_Command_Mission_Take))
	{
		UMissionDefinition* Mission = FindOffered(*Missions, Context.Command.Link);
		if (!Mission)
		{
			return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsMission.Gone"), LOCTEXT("Gone", "THIS PROBLEM IS NO LONGER ON THE BOARD.")));
		}
		if (!Missions->TakeMission(Mission))
		{
			return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsMission.Busy"), LOCTEXT("Busy", "ANOTHER MISSION IS UNDER WAY. FINISH IT FIRST.")));
		}
		return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsMission.Taken"), LOCTEXT("Taken", "{0}: MISSION TAKEN.")), Mission->Title));
	}

	if (Context.Command.Command.MatchesTagExact(TerminalsMissionTags::Terminal_Command_Mission_Drop))
	{
		return Missions->PostponeMission()
			? FTerminalCommandResult::Ok(Txt(TEXT("TerminalsMission.Dropped"), LOCTEXT("Dropped", "BACK ON THE BOARD.")))
			: FTerminalCommandResult::Fail();
	}

	// Report (and List used as a plain command).
	const UMissionDefinition* Running = Missions->IsMissionRunning() ? Missions->GetActiveMission() : nullptr;
	if (!Running)
	{
		return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsMission.NoneRunning"),
			LOCTEXT("NoneRunning", "NO MISSION UNDER WAY. {0} WAITING.")), FText::AsNumber(Missions->GetOfferedMissions().Num())));
	}
	FTerminalCommandResult Result;
	Result.Lines.Add(FText::Format(LOCTEXT("TitleLine", "{0} - {1}"), Running->Title, Status(*Missions, Running)));
	if (!Running->Briefing.IsEmpty())
	{
		Result.Lines.Add(Running->Briefing);
	}
	Result.Lines.Append(NoteLines(*Missions, Running));
	for (const FGameplayTag& Objective : Running->GetRequiredObjectives())
	{
		// "[-]": not yet, a step before it is not done.
		const FText Mark = Missions->IsObjectiveCompleted(Objective) ? LOCTEXT("MarkDone", "[X]")
			: (Missions->IsObjectivePending(Objective) ? LOCTEXT("MarkTodo", "[ ]") : LOCTEXT("MarkLater", "[-]"));
		int32 Current = 0;
		int32 Target = 1;
		Missions->GetObjectiveProgress(Objective, Current, Target);
		Result.Lines.Add(Target > 1
			? FText::Format(LOCTEXT("ObjectiveCount", "{0} {1} ({2}/{3})"), Mark, Running->GetObjectiveText(Objective), FText::AsNumber(Current), FText::AsNumber(Target))
			: FText::Format(LOCTEXT("ObjectiveLine", "{0} {1}"), Mark, Running->GetObjectiveText(Objective)));
	}
	FMissionReturnHold Hold;
	if (Missions->GetReturnHold(Hold))
	{
		Result.Lines.Add(FText::Format(LOCTEXT("ObjectiveLine", "{0} {1}"), LOCTEXT("MarkTodo", "[ ]"), Hold.Text));
	}
	else if (Missions->GetState() == EMissionRunState::Returning)
	{
		Result.Lines.Add(Txt(TEXT("TerminalsMission.ComeBack"), LOCTEXT("ComeBack", "ALL DONE. COME BACK TO THE CONTROL ROOM.")));
	}
	return Result;
}

FTerminalCommandStatus UTerminalMissionHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UMissionRunSubsystem* Missions = GetMissions(Context);
	if (!Missions)
	{
		return FTerminalCommandStatus();
	}
	if (Context.Command.Command.MatchesTagExact(TerminalsMissionTags::Terminal_Command_Mission_Take))
	{
		const UMissionDefinition* Mission = FindOffered(*Missions, Context.Command.Link);
		return Mission ? FTerminalCommandStatus::Make(Status(*Missions, Mission), true) : FTerminalCommandStatus();
	}
	if (const UMissionDefinition* Running = Missions->IsMissionRunning() ? Missions->GetActiveMission() : nullptr)
	{
		return FTerminalCommandStatus::Make(Status(*Missions, Running), Missions->GetPressureLevel() > 0);
	}
	const int32 Waiting = Missions->GetOfferedMissions().Num();
	return Waiting > 0
		? FTerminalCommandStatus::Make(FText::Format(Txt(TEXT("TerminalsMission.Waiting"), LOCTEXT("Waiting", "{0} WAITING")), FText::AsNumber(Waiting)), true)
		: FTerminalCommandStatus();
}

#undef LOCTEXT_NAMESPACE
