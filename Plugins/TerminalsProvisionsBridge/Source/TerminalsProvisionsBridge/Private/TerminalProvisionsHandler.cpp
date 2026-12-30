#include "TerminalProvisionsHandler.h"

#include "GameFramework/Actor.h"
#include "ProvisionsSettings.h"
#include "ProvisionsSubsystem.h"
#include "TerminalsProvisionsBridgeTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsProvisions"

namespace TerminalsProvisionsPrivate
{
	/** The dashboard warns under this many days. */
	constexpr float AlertDays = 2.f;

	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static FText OneDecimal(float Value)
	{
		FNumberFormattingOptions Format;
		Format.MaximumFractionalDigits = 1;
		return FText::AsNumber(Value, &Format);
	}

	static FName LevelId(ERationLevel Level)
	{
		return Level == ERationLevel::Minimal ? TEXT("Minimal") : (Level == ERationLevel::Reduced ? TEXT("Reduced") : TEXT("Full"));
	}

	static FText LevelName(ERationLevel Level)
	{
		switch (Level)
		{
		case ERationLevel::Reduced: return Txt(TEXT("TerminalsProvisions.Reduced"), LOCTEXT("Reduced", "REDUCED PORTIONS"));
		case ERationLevel::Minimal: return Txt(TEXT("TerminalsProvisions.Minimal"), LOCTEXT("Minimal", "SURVIVAL PORTIONS"));
		default: return Txt(TEXT("TerminalsProvisions.Full"), LOCTEXT("Full", "FULL PORTIONS"));
		}
	}

	static FText HungerName(ECrewHungerStage Stage)
	{
		switch (Stage)
		{
		case ECrewHungerStage::Hungry: return Txt(TEXT("TerminalsProvisions.Hungry"), LOCTEXT("Hungry", "HUNGRY"));
		case ECrewHungerStage::Starving: return Txt(TEXT("TerminalsProvisions.Starving"), LOCTEXT("Starving", "STARVING"));
		default: return Txt(TEXT("TerminalsProvisions.Fed"), LOCTEXT("Fed", "FED"));
		}
	}

	static bool IsColdBroken(const UProvisionsSubsystem& Food)
	{
		for (const FGameplayTag& Zone : Food.GetColdZones())
		{
			if (!Food.IsCold(Zone))
			{
				return true;
			}
		}
		return false;
	}
}

using namespace TerminalsProvisionsPrivate;

UTerminalProvisionsHandler::UTerminalProvisionsHandler()
{
	Commands.AddTag(TerminalsProvisionsBridgeTags::Terminal_Command_Food);
}

TArray<FTerminalEntry> UTerminalProvisionsHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(Context.Terminal);
	if (!Food)
	{
		return Entries;
	}
	const FGameplayTag& Tag = Context.Command.Command;
	if (Tag.MatchesTagExact(TerminalsProvisionsBridgeTags::Terminal_Command_Food_Alert))
	{
		const float Days = Food->GetDaysLeft();
		FText Label;
		if (Food->GetCrewHungerStage() == ECrewHungerStage::Starving)
		{
			Label = Txt(TEXT("TerminalsProvisions.Alert.Starving"), LOCTEXT("Alert.Starving", ">> THE CREW IS STARVING"));
		}
		else if (Days >= 0.f && Days < AlertDays)
		{
			Label = FText::Format(Txt(TEXT("TerminalsProvisions.Alert.Days"), LOCTEXT("Alert.Days", ">> FOOD FOR {0} DAY(S)")), OneDecimal(Days));
		}
		else if (IsColdBroken(*Food))
		{
			Label = Txt(TEXT("TerminalsProvisions.Alert.Cold"), LOCTEXT("Alert.Cold", ">> COLD STORE WITHOUT POWER"));
		}
		if (!Label.IsEmpty())
		{
			FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Kind = ETerminalEntryKind::Page;
			Entry.Target = Context.Command.Link;
			Entry.Label = Label;
		}
	}
	else if (Tag.MatchesTagExact(TerminalsProvisionsBridgeTags::Terminal_Command_Food_Rations))
	{
		for (const ERationLevel Level : { ERationLevel::Full, ERationLevel::Reduced, ERationLevel::Minimal })
		{
			FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Kind = ETerminalEntryKind::Command;
			Entry.Label = LevelName(Level);
			Entry.Command.Command = TerminalsProvisionsBridgeTags::Terminal_Command_Food_SetRations;
			Entry.Command.Link = LevelId(Level);
			Entry.Command.Delay = 0.f;
		}
	}
	return Entries;
}

FTerminalCommandResult UTerminalProvisionsHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(Context.Terminal);
	if (!Food)
	{
		return FTerminalCommandResult::Fail();
	}
	if (Context.Command.Command.MatchesTagExact(TerminalsProvisionsBridgeTags::Terminal_Command_Food_SetRations))
	{
		for (const ERationLevel Level : { ERationLevel::Full, ERationLevel::Reduced, ERationLevel::Minimal })
		{
			if (LevelId(Level) == Context.Command.Link)
			{
				Food->SetRations(Level);
				return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsProvisions.Chosen"), LOCTEXT("Chosen", "ORDER SENT: {0}.")), LevelName(Level)));
			}
		}
		return FTerminalCommandResult::Fail();
	}

	FTerminalCommandResult Result;
	const float Stored = Food->GetStock(UProvisionsSettings::Get()->FoodResource);
	const float Days = Food->GetDaysLeft();
	if (Stored >= 0.f)
	{
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsProvisions.Stored"), LOCTEXT("Stored", "RATIONS STORED: {0}")), OneDecimal(Stored)));
	}
	if (Days >= 0.f)
	{
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsProvisions.DaysLeft"), LOCTEXT("DaysLeft", "ENOUGH FOR {0} DAY(S) AT THIS RATE")), OneDecimal(Days)));
	}
	Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsProvisions.Crew"), LOCTEXT("Crew", "CREW: {0}")), HungerName(Food->GetCrewHungerStage())));
	if (!Food->GetColdZones().IsEmpty())
	{
		Result.Lines.Add(IsColdBroken(*Food)
			? Txt(TEXT("TerminalsProvisions.ColdLost"), LOCTEXT("ColdLost", "COLD STORE WITHOUT POWER: FRESH FOOD IS ROTTING"))
			: Txt(TEXT("TerminalsProvisions.ColdFine"), LOCTEXT("ColdFine", "COLD STORE: RUNNING")));
	}
	return Result;
}

FTerminalCommandStatus UTerminalProvisionsHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UProvisionsSubsystem* Food = UProvisionsSubsystem::Get(Context.Terminal);
	if (!Food)
	{
		return FTerminalCommandStatus();
	}
	const FGameplayTag& Tag = Context.Command.Command;
	if (Tag.MatchesTagExact(TerminalsProvisionsBridgeTags::Terminal_Command_Food_SetRations))
	{
		return Context.Command.Link == LevelId(Food->GetRations())
			? FTerminalCommandStatus::Make(Txt(TEXT("TerminalsProvisions.Current"), LOCTEXT("Current", "NOW"))) : FTerminalCommandStatus();
	}
	if (Tag.MatchesTagExact(TerminalsProvisionsBridgeTags::Terminal_Command_Food_Status))
	{
		const ECrewHungerStage Stage = Food->GetCrewHungerStage();
		return FTerminalCommandStatus::Make(HungerName(Stage), Stage == ECrewHungerStage::Starving);
	}
	return FTerminalCommandStatus();
}

#undef LOCTEXT_NAMESPACE
