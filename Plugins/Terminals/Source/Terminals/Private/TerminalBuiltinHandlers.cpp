#include "TerminalBuiltinHandlers.h"

#include "Event/GameplayEventBus.h"
#include "LockableInterface.h"
#include "Text/GameTextSettings.h"
#include "TerminalSubsystem.h"
#include "TerminalTags.h"
#include "TerminalsLog.h"

#include "GameFramework/Actor.h"

#define LOCTEXT_NAMESPACE "Terminals"

namespace TerminalBuiltinPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static FText NotLinked()
	{
		return Txt(TEXT("Terminals.NotLinked"), LOCTEXT("NotLinked", "DEVICE NOT RESPONDING."));
	}
}

using namespace TerminalBuiltinPrivate;

// ---- Locks -------------------------------------------------------------------------------------

UTerminalLockHandler::UTerminalLockHandler()
{
	Commands.AddTag(TerminalTags::Terminal_Command_Lock);
	Commands.AddTag(TerminalTags::Terminal_Command_Unlock);
	Commands.AddTag(TerminalTags::Terminal_Command_ToggleLock);
}

FTerminalCommandResult UTerminalLockHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	AActor* Target = Context.LinkedActor;
	if (!Target || !Target->GetClass()->ImplementsInterface(ULockableInterface::StaticClass()))
	{
		return FTerminalCommandResult::Fail(NotLinked());
	}
	const FGameplayTag& Command = Context.Command.Command;
	bool bLock = Command.MatchesTagExact(TerminalTags::Terminal_Command_Lock);
	if (Command.MatchesTagExact(TerminalTags::Terminal_Command_ToggleLock))
	{
		bLock = !ILockableInterface::IsObjectLocked(Target);
	}
	ILockableInterface::SetObjectLocked(Target, bLock, Context.User);
	return FTerminalCommandResult::Ok(bLock
		? Txt(TEXT("Terminals.Lock.Locked"), LOCTEXT("LockLocked", "LOCK ENGAGED."))
		: Txt(TEXT("Terminals.Lock.Unlocked"), LOCTEXT("LockUnlocked", "LOCK RELEASED.")));
}

FTerminalCommandStatus UTerminalLockHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	AActor* Target = Context.LinkedActor;
	if (!Target || !Target->GetClass()->ImplementsInterface(ULockableInterface::StaticClass()))
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Offline"), LOCTEXT("StatusOffline", "OFFLINE")), true);
	}
	return ILockableInterface::IsObjectLocked(Target)
		? FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Locked"), LOCTEXT("StatusLocked", "LOCKED")))
		: FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Unlocked"), LOCTEXT("StatusUnlocked", "OPEN")));
}

// ---- Blueprint function ------------------------------------------------------------------------

UTerminalFunctionHandler::UTerminalFunctionHandler()
{
	Commands.AddTag(TerminalTags::Terminal_Command_CallFunction);
}

FTerminalCommandResult UTerminalFunctionHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	AActor* Target = Context.LinkedActor;
	UFunction* Function = Target ? Target->FindFunction(Context.Command.Function) : nullptr;
	if (!Function)
	{
		return FTerminalCommandResult::Fail(NotLinked());
	}
	if (Function->ParmsSize > 0 || Function->NumParms > 0)
	{
		UE_LOG(LogTerminals, Warning, TEXT("[Terminals] %s::%s takes parameters: CallFunction only calls functions without any."),
			*Target->GetName(), *Context.Command.Function.ToString());
		return FTerminalCommandResult::Fail();
	}
	Target->ProcessEvent(Function, nullptr);
	return FTerminalCommandResult::Ok();
}

// ---- Bus event and knowledge -------------------------------------------------------------------

UTerminalEventHandler::UTerminalEventHandler()
{
	Commands.AddTag(TerminalTags::Terminal_Command_PublishEvent);
	Commands.AddTag(TerminalTags::Terminal_Command_Learn);
}

FTerminalCommandResult UTerminalEventHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	if (!Context.Command.Target.IsValid())
	{
		return FTerminalCommandResult::Fail();
	}
	if (Context.Command.Command.MatchesTagExact(TerminalTags::Terminal_Command_Learn))
	{
		if (UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(Context.Terminal))
		{
			Subsystem->Teach(FGameplayTagContainer(Context.Command.Target), Context.Terminal);
		}
		return FTerminalCommandResult::Ok();
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(Context.Terminal))
	{
		FGameplayTagContainer Tags;
		if (Context.Command.TargetB.IsValid())
		{
			Tags.AddTag(Context.Command.TargetB);
		}
		Bus->PublishEventWithDetails(Context.Command.Target, Context.Terminal, Tags, Context.Command.Value, Context.Command.Link, Context.User);
	}
	return FTerminalCommandResult::Ok();
}

#undef LOCTEXT_NAMESPACE
