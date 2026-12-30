#include "TerminalShortcutHandler.h"

#include "GameFramework/Actor.h"
#include "ShortcutNetworkDefinition.h"
#include "ShortcutSubsystem.h"
#include "TerminalsShortcutsTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsShortcuts"

namespace TerminalsShortcutsPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static FText StateText(EShortcutState State)
	{
		switch (State)
		{
		case EShortcutState::Open: return Txt(TEXT("TerminalsShortcuts.Open"), LOCTEXT("Open", "OPEN"));
		case EShortcutState::Blocked: return Txt(TEXT("TerminalsShortcuts.Blocked"), LOCTEXT("Blocked", "BLOCKED"));
		default: return Txt(TEXT("TerminalsShortcuts.Shut"), LOCTEXT("Shut", "SHUT"));
		}
	}
}

using namespace TerminalsShortcutsPrivate;

UTerminalShortcutHandler::UTerminalShortcutHandler()
{
	Commands.AddTag(TerminalsShortcutsTags::Terminal_Command_Shortcut);
}

TArray<FTerminalEntry> UTerminalShortcutHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(Context.Terminal);
	if (!Shortcuts)
	{
		return Entries;
	}
	for (const FGameplayTag& Tag : Shortcuts->GetKnownShortcuts())
	{
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Shortcuts->GetShortcutName(Tag);
		Entry.Command.Command = TerminalsShortcutsTags::Terminal_Command_Shortcut_Info;
		Entry.Command.Link = Tag.GetTagName();
		Entry.Command.Delay = 0.f;
	}
	return Entries;
}

FTerminalCommandResult UTerminalShortcutHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	const UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(Context.Terminal);
	if (!Shortcuts)
	{
		return FTerminalCommandResult::Fail();
	}
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Context.Command.Link, /*ErrorIfNotFound*/ false);
	const EShortcutState State = Tag.IsValid() ? Shortcuts->GetShortcutState(Tag) : EShortcutState::Unknown;
	if (State == EShortcutState::Unknown)
	{
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsShortcuts.None"), LOCTEXT("None", "NO WAY THROUGH LISTED.")));
	}

	FTerminalCommandResult Result;
	Result.Lines.Add(FText::Format(LOCTEXT("TitleLine", "{0} - {1}"), Shortcuts->GetShortcutName(Tag), StateText(State)));
	const UShortcutNetworkDefinition* Network = Shortcuts->GetNetwork();
	const FShortcutDef* Def = Network ? Network->FindShortcut(Tag) : nullptr;
	switch (State)
	{
	case EShortcutState::Spotted:
		if (Def && !Def->Hint.IsEmpty())
		{
			Result.Lines.Add(Def->Hint);
		}
		break;
	case EShortcutState::Blocked:
		Result.Lines.Add(Txt(TEXT("TerminalsShortcuts.InTheWay"), LOCTEXT("InTheWay", "OPENED, BUT OUT OF USE FOR NOW.")));
		break;
	default:
		if (Def)
		{
			Result.Lines.Add(Def->bCrewUsesIt
				? Txt(TEXT("TerminalsShortcuts.Crew"), LOCTEXT("Crew", "THE CREW GOES THROUGH IT TOO."))
				: Txt(TEXT("TerminalsShortcuts.OnlyYou"), LOCTEXT("OnlyYou", "NOT ON THE CREW'S USUAL WAYS.")));
		}
		break;
	}
	return Result;
}

FTerminalCommandStatus UTerminalShortcutHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(Context.Terminal);
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Context.Command.Link, /*ErrorIfNotFound*/ false);
	if (!Shortcuts || !Tag.IsValid() || Shortcuts->GetShortcutState(Tag) == EShortcutState::Unknown)
	{
		return FTerminalCommandStatus();
	}
	const EShortcutState State = Shortcuts->GetShortcutState(Tag);
	return FTerminalCommandStatus::Make(StateText(State), State == EShortcutState::Blocked);
}

#undef LOCTEXT_NAMESPACE
