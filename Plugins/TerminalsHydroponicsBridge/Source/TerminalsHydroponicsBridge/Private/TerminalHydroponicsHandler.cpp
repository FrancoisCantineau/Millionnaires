#include "TerminalHydroponicsHandler.h"

#include "GameFramework/Actor.h"
#include "HydroponicsSettings.h"
#include "HydroponicsSubsystem.h"
#include "TerminalsHydroponicsBridgeTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsHydroponics"

namespace TerminalsHydroponicsPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	/** Game text TerminalsHydroponics.Farm.<zone tag>, else the end of the tag. */
	static FText FarmName(const FGameplayTag& Zone)
	{
		FString Short = Zone.ToString();
		int32 Dot = INDEX_NONE;
		if (Short.FindLastChar(TEXT('.'), Dot))
		{
			Short.RightChopInline(Dot + 1);
		}
		return GameText::Get(FName(*(TEXT("TerminalsHydroponics.Farm.") + Zone.ToString())), FText::FromString(Short.ToUpper()));
	}

	static FText Percent(float Value01)
	{
		return FText::AsNumber(FMath::RoundToInt(Value01 * 100.f));
	}

	/** The worst trouble in a word, empty if none. */
	static FText Trouble(const UHydroponicsSubsystem& Farms, const FGameplayTag& Zone)
	{
		if (Farms.HasTrouble(Zone, EHydroTrouble::Light))
		{
			return Txt(TEXT("TerminalsHydroponics.NoPower"), LOCTEXT("NoPower", "NO POWER"));
		}
		if (Farms.HasTrouble(Zone, EHydroTrouble::Water))
		{
			return Txt(TEXT("TerminalsHydroponics.NoWater"), LOCTEXT("NoWater", "NO WATER"));
		}
		if (Farms.HasTrouble(Zone, EHydroTrouble::Infestation))
		{
			return Txt(TEXT("TerminalsHydroponics.Infested"), LOCTEXT("Infested", "INFESTED"));
		}
		return Farms.HasTrouble(Zone, EHydroTrouble::Nutrients) ? Txt(TEXT("TerminalsHydroponics.Hungry"), LOCTEXT("Hungry", "NO NUTRIENTS")) : FText::GetEmpty();
	}
}

using namespace TerminalsHydroponicsPrivate;

UTerminalHydroponicsHandler::UTerminalHydroponicsHandler()
{
	Commands.AddTag(TerminalsHydroponicsBridgeTags::Terminal_Command_Farm);
}

TArray<FTerminalEntry> UTerminalHydroponicsHandler::GetListEntries_Implementation(const FTerminalCommandContext& Context) const
{
	TArray<FTerminalEntry> Entries;
	const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(Context.Terminal);
	if (!Farms)
	{
		return Entries;
	}
	auto Add = [&Entries](const FText& Label, const FGameplayTag& Command, FName Link)
	{
		FTerminalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Kind = ETerminalEntryKind::Command;
		Entry.Label = Label;
		Entry.Command.Command = Command;
		Entry.Command.Link = Link;
		Entry.Command.Delay = 0.f;
	};
	if (Context.Command.Command.MatchesTagExact(TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_List))
	{
		for (const FGameplayTag& Zone : Farms->GetFarmZones())
		{
			Add(FarmName(Zone), TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_Info, Zone.GetTagName());
		}
	}
	else if (Context.Command.Command.MatchesTagExact(TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_Crops))
	{
		for (const FHydroCrop& Crop : UHydroponicsSettings::Get()->Crops)
		{
			Add(FText::Format(Txt(TEXT("TerminalsHydroponics.CropLine"), LOCTEXT("CropLine", "{0}: {1} PER BED IN {2} H")), UHydroponicsSubsystem::GetCropName(Crop.Id),
				FText::AsNumber(FMath::RoundToInt(Crop.Yield)), FText::AsNumber(FMath::RoundToInt(Crop.GrowHours))),
				TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_SetCrop, Crop.Id);
		}
	}
	return Entries;
}

FTerminalCommandResult UTerminalHydroponicsHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(Context.Terminal);
	if (!Farms)
	{
		return FTerminalCommandResult::Fail();
	}
	if (Context.Command.Command.MatchesTagExact(TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_SetCrop))
	{
		bool bDone = false;
		for (const FGameplayTag& Zone : Farms->GetFarmZones())
		{
			bDone |= Farms->SetNextCrop(Zone, Context.Command.Link);
		}
		return bDone ? FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsHydroponics.CropSet"), LOCTEXT("CropSet", "NEXT IN THE FREE BEDS: {0}.")),
			UHydroponicsSubsystem::GetCropName(Context.Command.Link))) : FTerminalCommandResult::Fail();
	}

	const FGameplayTag Zone = FGameplayTag::RequestGameplayTag(Context.Command.Link, /*ErrorIfNotFound*/ false);
	FHydroFarmReport Report;
	if (!Zone.IsValid() || !Farms->GetReport(Zone, Report))
	{
		return FTerminalCommandResult::Fail();
	}
	FTerminalCommandResult Result;
	if (!Report.bRunning)
	{
		Result.Lines.Add(Report.bPowered ? Txt(TEXT("TerminalsHydroponics.HowToStart"), LOCTEXT("HowToStart", "PUMPS AND LIGHTS ARE OFF. SOMEBODY MUST RESTART THEM ON SITE."))
			: Txt(TEXT("TerminalsHydroponics.PowerFirst"), LOCTEXT("PowerFirst", "NO POWER IN THIS ZONE. RESTORE IT FIRST.")));
		return Result;
	}
	Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsHydroponics.Levels"), LOCTEXT("Levels", "WATER {0} %  NUTRIENTS {1} %  INVADED {2} %")),
		Percent(Report.Water01), Percent(Report.Nutrients01), Percent(Report.Infestation01)));
	Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsHydroponics.Beds"), LOCTEXT("Beds", "BEDS: {0} GROWING, {1} RIPE, {2} DEAD")),
		FText::AsNumber(Report.Growing), FText::AsNumber(Report.Ripe), FText::AsNumber(Report.Dead)));
	if (Report.RipeUnits >= 1.f)
	{
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsHydroponics.Ready"), LOCTEXT("Ready", "{0} RATIONS READY TO PICK")), FText::AsNumber(FMath::FloorToInt(Report.RipeUnits))));
	}
	else if (Report.HoursToRipe >= 0.f)
	{
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsHydroponics.Next"), LOCTEXT("Next", "NEXT HARVEST IN {0} H")), FText::AsNumber(FMath::CeilToInt(Report.HoursToRipe))));
	}
	else
	{
		Result.Lines.Add(Txt(TEXT("TerminalsHydroponics.Nothing"), LOCTEXT("Nothing", "NOTHING GROWS.")));
	}
	const FText Worst = Trouble(*Farms, Zone);
	if (!Worst.IsEmpty())
	{
		Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsHydroponics.Warning"), LOCTEXT("Warning", "WARNING: {0}")), Worst));
	}
	return Result;
}

FTerminalCommandStatus UTerminalHydroponicsHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(Context.Terminal);
	if (!Farms)
	{
		return FTerminalCommandStatus();
	}
	const FGameplayTag& Tag = Context.Command.Command;
	if (Tag.MatchesTagExact(TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_SetCrop))
	{
		for (const FGameplayTag& Zone : Farms->GetFarmZones())
		{
			FHydroFarm Farm;
			if (Farms->GetFarm(Zone, Farm) && Farm.NextCrop == Context.Command.Link)
			{
				return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsHydroponics.Current"), LOCTEXT("Current", "NEXT")));
			}
		}
		return FTerminalCommandStatus();
	}
	const FGameplayTag Zone = FGameplayTag::RequestGameplayTag(Context.Command.Link, /*ErrorIfNotFound*/ false);
	FHydroFarmReport Report;
	if (!Tag.MatchesTagExact(TerminalsHydroponicsBridgeTags::Terminal_Command_Farm_Info) || !Zone.IsValid() || !Farms->GetReport(Zone, Report))
	{
		return FTerminalCommandStatus();
	}
	if (!Report.bRunning)
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsHydroponics.Stopped"), LOCTEXT("Stopped", "STOPPED")), true);
	}
	const FText Worst = Trouble(*Farms, Zone);
	if (!Worst.IsEmpty())
	{
		return FTerminalCommandStatus::Make(Worst, true);
	}
	return FTerminalCommandStatus::Make(Report.Ripe > 0 ? Txt(TEXT("TerminalsHydroponics.Ripe"), LOCTEXT("Ripe", "RIPE"))
		: Txt(TEXT("TerminalsHydroponics.Growing"), LOCTEXT("Growing", "GROWING")));
}

#undef LOCTEXT_NAMESPACE
