#include "TerminalsPassagesBridge.h"

#include "PassageBase.h"
#include "PassageBulkhead.h"
#include "PassageElevator.h"
#include "PassageSubsystem.h"
#include "PassagesTags.h"
#include "TerminalSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsPassages"

namespace TerminalsPassagesTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Passages, "Terminal.Command.Passages", "Terminal commands on elevators, bulkheads and passages.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Passages_Elevator_Call, "Terminal.Command.Passages.Elevator.Call", "Sends the linked elevator to stop Value.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Passages_Seal, "Terminal.Command.Passages.Seal", "Orders the bulkheads of Target shut.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Passages_Unseal, "Terminal.Command.Passages.Unseal", "Lifts the manual seal order of Target.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Passages_Bulkhead_Open, "Terminal.Command.Passages.Bulkhead.Open", "Forces the linked bulkhead open.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Terminal_Command_Passages_Open, "Terminal.Command.Passages.Open", "Opens the linked passage for good.");
}

namespace TerminalsPassagesPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static FText NotLinked()
	{
		return Txt(TEXT("Terminals.NotLinked"), LOCTEXT("NotLinked", "DEVICE NOT RESPONDING."));
	}

	/** Why it does not work: broken down, or no current. */
	static FText NoPower(const APassageBase* Passage)
	{
		return Passage && Passage->IsOutOfService()
			? Txt(TEXT("TerminalsPassages.OutOfService"), LOCTEXT("OutOfService", "OUT OF SERVICE"))
			: Txt(TEXT("TerminalsPassages.NoPower"), LOCTEXT("NoPower", "NO POWER"));
	}
}

using namespace TerminalsPassagesPrivate;
using namespace TerminalsPassagesTags;

UTerminalPassagesHandler::UTerminalPassagesHandler()
{
	Commands.AddTag(Terminal_Command_Passages);
}

APassageBase* UTerminalPassagesHandler::FindPassage(const FTerminalCommandContext& Context)
{
	if (APassageBase* Linked = Cast<APassageBase>(Context.LinkedActor))
	{
		return Linked;
	}
	UPassageSubsystem* Passages = UPassageSubsystem::Get(Context.Terminal);
	return Passages && !Context.Command.Link.IsNone() ? Passages->FindPassage(Context.Command.Link) : nullptr;
}

FTerminalCommandResult UTerminalPassagesHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	const FGameplayTag& Tag = Context.Command.Command;
	UPassageSubsystem* Passages = UPassageSubsystem::Get(Context.Terminal);
	if (!Passages)
	{
		return FTerminalCommandResult::Fail();
	}

	if (Tag.MatchesTagExact(Terminal_Command_Passages_Seal))
	{
		Passages->SealZone(Context.Command.Target, Context.Command.Floor, PassagesTags::Passage_Seal_Manual);
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsPassages.Sealed"), LOCTEXT("Sealed", "BULKHEADS CLOSING.")));
	}
	if (Tag.MatchesTagExact(Terminal_Command_Passages_Unseal))
	{
		Passages->UnsealZone(Context.Command.Target, Context.Command.Floor, PassagesTags::Passage_Seal_Manual);
		FGameplayTag Reason;
		if (Passages->IsSealed(Context.Command.Target, Context.Command.Floor, FGameplayTagContainer(), Reason))
		{
			return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsPassages.StillSealed"),
				LOCTEXT("StillSealed", "MANUAL ORDER LIFTED. BULKHEADS STAY SHUT: EMERGENCY IN PROGRESS.")));
		}
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsPassages.Unsealed"), LOCTEXT("Unsealed", "BULKHEADS OPENING.")));
	}

	APassageBase* Passage = FindPassage(Context);
	if (!Passage)
	{
		return FTerminalCommandResult::Fail(NotLinked());
	}

	if (Tag.MatchesTagExact(Terminal_Command_Passages_Elevator_Call))
	{
		APassageElevator* Elevator = Cast<APassageElevator>(Passage);
		if (!Elevator)
		{
			return FTerminalCommandResult::Fail(NotLinked());
		}
		if (!Elevator->IsPowered())
		{
			return FTerminalCommandResult::Fail(NoPower(Passage));
		}
		if (Elevator->IsStuck())
		{
			return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsPassages.Stuck"), LOCTEXT("Stuck", "CABIN STUCK BETWEEN FLOORS.")));
		}
		const int32 Stop = FMath::RoundToInt(Context.Command.Value);
		if (!Elevator->RequestStop(Stop))
		{
			return FTerminalCommandResult::Fail();
		}
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsPassages.Called"), LOCTEXT("Called", "CABIN CALLED.")));
	}
	if (Tag.MatchesTagExact(Terminal_Command_Passages_Bulkhead_Open))
	{
		APassageBulkhead* Bulkhead = Cast<APassageBulkhead>(Passage);
		if (!Bulkhead)
		{
			return FTerminalCommandResult::Fail(NotLinked());
		}
		if (!Bulkhead->IsPowered())
		{
			return FTerminalCommandResult::Fail(NoPower(Passage));
		}
		return Bulkhead->RemoteOpen()
			? FTerminalCommandResult::Ok(Txt(TEXT("TerminalsPassages.Override"), LOCTEXT("Override", "OVERRIDE ACCEPTED. BULKHEAD OPENING.")))
			: FTerminalCommandResult::Fail();
	}
	if (Tag.MatchesTagExact(Terminal_Command_Passages_Open))
	{
		const int32 Count = Passages->OpenPassages(FGameplayTag(), Passage->GetPersistentId());
		return Count > 0 ? FTerminalCommandResult::Ok() : FTerminalCommandResult::Fail();
	}
	return FTerminalCommandResult::Fail();
}

FTerminalCommandStatus UTerminalPassagesHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const FGameplayTag& Tag = Context.Command.Command;
	const UPassageSubsystem* Passages = UPassageSubsystem::Get(Context.Terminal);
	if (!Passages)
	{
		return FTerminalCommandStatus();
	}
	if (Tag.MatchesTagExact(Terminal_Command_Passages_Seal) || Tag.MatchesTagExact(Terminal_Command_Passages_Unseal))
	{
		FGameplayTag Reason;
		return Passages->IsSealed(Context.Command.Target, Context.Command.Floor, FGameplayTagContainer(), Reason)
			? FTerminalCommandStatus::Make(Txt(TEXT("TerminalsPassages.Status.Sealed"), LOCTEXT("StatusSealed", "SEALED")), true)
			: FTerminalCommandStatus::Make(Txt(TEXT("TerminalsPassages.Status.Open"), LOCTEXT("StatusOpen", "OPEN")));
	}

	const APassageBase* Passage = FindPassage(Context);
	if (!Passage)
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Offline"), LOCTEXT("Offline", "OFFLINE")), true);
	}
	if (!Passage->IsPowered())
	{
		return FTerminalCommandStatus::Make(NoPower(Passage), true);
	}
	if (const APassageElevator* Elevator = Cast<APassageElevator>(Passage))
	{
		if (Elevator->IsStuck())
		{
			return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsPassages.Status.Stuck"), LOCTEXT("StatusStuck", "STUCK")), true);
		}
		if (Elevator->IsMoving())
		{
			return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsPassages.Status.Moving"), LOCTEXT("StatusMoving", "MOVING")));
		}
		return FTerminalCommandStatus::Make(FText::Format(Txt(TEXT("TerminalsPassages.Status.Floor"), LOCTEXT("StatusFloor", "FLOOR {0}")),
			FText::AsNumber(Elevator->GetCurrentStop() + 1)));
	}
	if (const APassageBulkhead* Bulkhead = Cast<APassageBulkhead>(Passage))
	{
		return Bulkhead->IsSealed()
			? FTerminalCommandStatus::Make(Txt(TEXT("TerminalsPassages.Status.Sealed"), LOCTEXT("StatusSealed", "SEALED")), true)
			: FTerminalCommandStatus::Make(Txt(TEXT("TerminalsPassages.Status.Open"), LOCTEXT("StatusOpen", "OPEN")));
	}
	return FTerminalCommandStatus();
}

// ---- Bridge ------------------------------------------------------------------------------------

void UTerminalsPassagesBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UTerminalSubsystem* TerminalSubsystem = Collection.InitializeDependency<UTerminalSubsystem>();
	Super::Initialize(Collection);
	Terminals = TerminalSubsystem;
	if (TerminalSubsystem)
	{
		Handler = NewObject<UTerminalPassagesHandler>(TerminalSubsystem);
		TerminalSubsystem->RegisterHandler(Handler);
	}
}

void UTerminalsPassagesBridge::Deinitialize()
{
	if (UTerminalSubsystem* TerminalSubsystem = Terminals.Get())
	{
		TerminalSubsystem->UnregisterHandler(Handler);
	}
	Handler = nullptr;
	Super::Deinitialize();
}

#undef LOCTEXT_NAMESPACE
