#include "TerminalEndingHandler.h"

#include "EndingSubsystem.h"
#include "EndingsTerminalsTags.h"
#include "GameFramework/Actor.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"

#define LOCTEXT_NAMESPACE "EndingsTerminals"

UTerminalEndingHandler::UTerminalEndingHandler()
{
	Commands.AddTag(EndingsTerminalsTags::Terminal_Command_Ending);
}

TArray<FTerminalEntry> UTerminalEndingHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UEndingSubsystem* Endings = UEndingSubsystem::Get(Context.Terminal);
	const FEndingStage* Stage = Endings ? Endings->GetStage() : nullptr;
	if (!Stage)
	{
		return Entries;
	}
	const FName Place = Context.Command.Link;

	FTerminalEntry& State = Entries.AddDefaulted_GetRef();
	State.Kind = ETerminalEntryKind::Command;
	State.Label = Stage->Title;
	State.Command.Command = EndingsTerminalsTags::Terminal_Command_Ending_State;
	State.Command.Delay = 0.f;

	for (const FEndingOffer& Offer : Endings->GetOffers(Place))
	{
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Offer.Choice.Label;
		Entry.Command.Command = EndingsTerminalsTags::Terminal_Command_Ending_Choose;
		Entry.Command.Link = Offer.Choice.Id;
		Entry.Command.Function = Place;
		if (Offer.IsOpen())
		{
			Entry.Confirm = Offer.Choice.Confirm;
		}
		else
		{
			Entry.Command.Delay = 0.f; // nothing to process: it says what is missing
		}
	}
	return Entries;
}

FTerminalCommandResult UTerminalEndingHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UEndingSubsystem* Endings = UEndingSubsystem::Get(Context.Terminal);
	const FEndingStage* Stage = Endings ? Endings->GetStage() : nullptr;
	if (!Stage)
	{
		return FTerminalCommandResult::Fail();
	}
	if (Context.Command.Command.MatchesTagExact(EndingsTerminalsTags::Terminal_Command_Ending_Choose))
	{
		FText Answer;
		return Endings->Choose(Context.Command.Link, Context.Command.Function, Context.User, Answer)
			? FTerminalCommandResult::Ok(Answer) : FTerminalCommandResult::Fail(Answer);
	}
	FTerminalDocument Page;
	Page.Title = Stage->Title;
	Page.Body = Stage->Body;
	return FTerminalCommandResult::Open(Page);
}

FTerminalCommandStatus UTerminalEndingHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UEndingSubsystem* Endings = UEndingSubsystem::Get(Context.Terminal);
	const FEndingStage* Stage = Endings ? Endings->GetStage() : nullptr;
	if (!Stage)
	{
		return FTerminalCommandStatus();
	}
	if (Context.Command.Command.MatchesTagExact(EndingsTerminalsTags::Terminal_Command_Ending_Choose))
	{
		const TArray<FEndingOffer> Offers = Endings->GetOffers(Context.Command.Function);
		const FEndingOffer* Offer = Offers.FindByPredicate([&Context](const FEndingOffer& Each) { return Each.Choice.Id == Context.Command.Link; });
		return Offer && !Offer->IsOpen()
			? FTerminalCommandStatus::Make(GameText::Get(TEXT("EndingTerminals.Held"), LOCTEXT("Held", "HELD"))) : FTerminalCommandStatus();
	}
	const double Left = Endings->GetWaitLeft();
	const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(Context.Terminal);
	const double Hour = Clock ? Clock->HoursToGameSeconds(1.f) : 0.0;
	if (Left >= 0.0 && Hour > 0.0)
	{
		return FTerminalCommandStatus::Make(FText::Format(GameText::Get(TEXT("EndingTerminals.Hours"), LOCTEXT("Hours", "IN {0} H")),
			FText::AsNumber(FMath::Max(1, FMath::CeilToInt(Left / Hour)))));
	}
	return Stage->Choices.Num() > 0
		? FTerminalCommandStatus::Make(GameText::Get(TEXT("EndingTerminals.Waiting"), LOCTEXT("Waiting", "TO DECIDE")), true) : FTerminalCommandStatus();
}

#undef LOCTEXT_NAMESPACE
