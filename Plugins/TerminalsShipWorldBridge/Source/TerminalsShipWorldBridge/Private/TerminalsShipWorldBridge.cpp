#include "TerminalsShipWorldBridge.h"

#include "Map/Doors/ShipDoor.h"
#include "ShipWorldTags.h"
#include "TerminalActor.h"
#include "TerminalSubsystem.h"
#include "TerminalsShipWorldSettings.h"
#include "TerminalsShipWorldTags.h"
#include "Text/GameTextSettings.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "TerminalsShipWorld"

namespace TerminalsShipWorldPrivate
{
	static FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	static FText ZoneName(const FGameplayTag& Zone)
	{
		return Zone.IsValid() ? UIncidentManager::GetZoneDisplayName(Zone) : Txt(TEXT("TerminalsShipWorld.WholeShip"), LOCTEXT("WholeShip", "whole ship"));
	}

	static FText FaultText(const FGameplayTag& Zone)
	{
		return FText::Format(Txt(TEXT("TerminalsShipWorld.Fault"),
			LOCTEXT("Fault", "FAULT DETECTED IN {0}. REMOTE RESTART REFUSED: REPAIR REQUIRED ON SITE.")), ZoneName(Zone));
	}

	/** Saved id of the cut a terminal made on Zone / Floor. */
	static FName CutKey(const FGameplayTag& Zone, int32 Floor)
	{
		return FName(*FString::Printf(TEXT("ShipPower.Cut.%s.%d"), *Zone.ToString(), Floor));
	}

	/** Zone a reroute powered by cutting Payer (restoring Payer cuts it again). */
	static FName RerouteKey(const FGameplayTag& Payer, int32 Floor)
	{
		return FName(*FString::Printf(TEXT("ShipPower.Reroute.%s.%d"), *Payer.ToString(), Floor));
	}

	static UIncidentManager* GetIncidents(const FTerminalCommandContext& Context)
	{
		return UIncidentManager::Get(Context.Terminal);
	}
}

using namespace TerminalsShipWorldPrivate;

// =============================================================================================
// Power
// =============================================================================================

UTerminalShipPowerHandler::UTerminalShipPowerHandler()
{
	Commands.AddTag(TerminalsShipWorldTags::Terminal_Command_Ship_Power);
}

FTerminalCommandResult UTerminalShipPowerHandler::Cut(UIncidentManager& Incidents, UTerminalSubsystem* Terminals, const FGameplayTag& Zone, int32 Floor) const
{
	if (Incidents.IsPowerCut(Zone, Floor))
	{
		return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsShipWorld.AlreadyCut"), LOCTEXT("AlreadyCut", "{0}: ALREADY WITHOUT POWER.")), ZoneName(Zone)));
	}
	const FGuid Id = Incidents.CutPower(Zone, Floor);
	if (Terminals && Id.IsValid())
	{
		Terminals->SetText(CutKey(Zone, Floor), Id.ToString());
	}
	return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsShipWorld.Cut"), LOCTEXT("Cut", "POWER CUT: {0}.")), ZoneName(Zone)));
}

FTerminalCommandResult UTerminalShipPowerHandler::Restore(UIncidentManager& Incidents, UTerminalSubsystem* Terminals, const FGameplayTag& Zone, int32 Floor) const
{
	if (!Incidents.IsPowerCut(Zone, Floor))
	{
		return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsShipWorld.AlreadyOn"), LOCTEXT("AlreadyOn", "{0}: ALREADY POWERED.")), ZoneName(Zone)));
	}

	FGuid OurCut;
	const FString Saved = Terminals ? Terminals->GetText(CutKey(Zone, Floor)) : FString();
	FShipIncident Existing;
	const bool bOurs = !Saved.IsEmpty() && FGuid::Parse(Saved, OurCut) && Incidents.GetIncident(OurCut, Existing);

	if (bOurs)
	{
		Incidents.ResolveIncident(OurCut);
		Terminals->ClearText(CutKey(Zone, Floor));
	}
	else if (GetDefault<UTerminalsShipWorldSettings>()->bRestoreOnlyTerminalCuts)
	{
		return FTerminalCommandResult::Fail(FaultText(Zone));
	}
	else
	{
		Incidents.RestorePower(Zone, Floor, true);
	}

	// Another problem may keep it dark (a fire out of control).
	FTerminalCommandResult Result = Incidents.IsPowerCut(Zone, Floor) ? FTerminalCommandResult::Fail(FaultText(Zone))
		: FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsShipWorld.Restored"), LOCTEXT("Restored", "POWER RESTORED: {0}.")), ZoneName(Zone)));

	// This zone was paying for a reroute: the power goes back where it came from.
	if (Terminals)
	{
		const FString Powered = Terminals->GetText(RerouteKey(Zone, Floor));
		const FGameplayTag Other = Powered.IsEmpty() ? FGameplayTag() : FGameplayTag::RequestGameplayTag(FName(*Powered), false);
		Terminals->ClearText(RerouteKey(Zone, Floor));
		if (Other.IsValid() && !Incidents.IsPowerCut(Other, Floor))
		{
			const FGuid Id = Incidents.CutPower(Other, Floor);
			if (Id.IsValid())
			{
				Terminals->SetText(CutKey(Other, Floor), Id.ToString());
			}
			Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsShipWorld.RerouteUndone"), LOCTEXT("RerouteUndone", "{0} LOSES THE DIVERTED POWER.")), ZoneName(Other)));
		}
	}
	return Result;
}

FTerminalCommandResult UTerminalShipPowerHandler::Reroute(UIncidentManager& Incidents, UTerminalSubsystem* Terminals, const FGameplayTag& Zone, const FGameplayTag& Payer, int32 Floor) const
{
	if (!Payer.IsValid() || Payer == Zone)
	{
		return FTerminalCommandResult::Fail();
	}
	if (!Incidents.IsPowerCut(Zone, Floor))
	{
		return FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsShipWorld.AlreadyOn"), LOCTEXT("AlreadyOn", "{0}: ALREADY POWERED.")), ZoneName(Zone)));
	}
	if (Incidents.IsPowerCut(Payer, Floor))
	{
		return FTerminalCommandResult::Fail(FText::Format(Txt(TEXT("TerminalsShipWorld.NoSource"),
			LOCTEXT("NoSource", "{0} HAS NO POWER TO GIVE.")), ZoneName(Payer)));
	}

	if (!Incidents.CanRestorePower(Zone, Floor))
	{
		return FTerminalCommandResult::Fail(FaultText(Zone)); // burning or swallowed: no current holds there
	}

	// The failure stays where it is, but the zone is fed from elsewhere: end its cuts, cut the payer.
	Incidents.RestorePower(Zone, Floor, true);
	if (Terminals)
	{
		Terminals->ClearText(CutKey(Zone, Floor));
	}
	const FGuid Id = Incidents.CutPower(Payer, Floor);
	if (Terminals && Id.IsValid())
	{
		Terminals->SetText(CutKey(Payer, Floor), Id.ToString());
		Terminals->SetText(RerouteKey(Payer, Floor), Zone.ToString());
	}

	FTerminalCommandResult Result = FTerminalCommandResult::Ok(FText::Format(Txt(TEXT("TerminalsShipWorld.Rerouted"),
		LOCTEXT("Rerouted", "POWER DIVERTED FROM {1} TO {0}.")), ZoneName(Zone), ZoneName(Payer)));
	Result.Lines.Add(FText::Format(Txt(TEXT("TerminalsShipWorld.PayerDark"), LOCTEXT("PayerDark", "{0} IS NOW WITHOUT POWER.")), ZoneName(Payer)));
	return Result;
}

FTerminalCommandResult UTerminalShipPowerHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	UIncidentManager* Incidents = GetIncidents(Context);
	if (!Incidents)
	{
		return FTerminalCommandResult::Fail();
	}
	UTerminalSubsystem* Terminals = UTerminalSubsystem::Get(Context.Terminal);
	const FTerminalCommand& Command = Context.Command;
	const FGameplayTag& Tag = Command.Command;

	if (Tag.MatchesTagExact(TerminalsShipWorldTags::Terminal_Command_Ship_Power_Cut))
	{
		return Cut(*Incidents, Terminals, Command.Target, Command.Floor);
	}
	if (Tag.MatchesTagExact(TerminalsShipWorldTags::Terminal_Command_Ship_Power_Restore))
	{
		return Restore(*Incidents, Terminals, Command.Target, Command.Floor);
	}
	if (Tag.MatchesTagExact(TerminalsShipWorldTags::Terminal_Command_Ship_Power_Toggle))
	{
		return Incidents->IsPowerCut(Command.Target, Command.Floor)
			? Restore(*Incidents, Terminals, Command.Target, Command.Floor)
			: Cut(*Incidents, Terminals, Command.Target, Command.Floor);
	}
	if (Tag.MatchesTagExact(TerminalsShipWorldTags::Terminal_Command_Ship_Power_Reroute))
	{
		return Reroute(*Incidents, Terminals, Command.Target, Command.TargetB, Command.Floor);
	}
	return FTerminalCommandResult::Fail();
}

FTerminalCommandStatus UTerminalShipPowerHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UIncidentManager* Incidents = GetIncidents(Context);
	if (!Incidents)
	{
		return FTerminalCommandStatus();
	}
	return Incidents->IsPowerCut(Context.Command.Target, Context.Command.Floor)
		? FTerminalCommandStatus::Make(Txt(TEXT("TerminalsShipWorld.Status.Off"), LOCTEXT("StatusOff", "OFF")), true)
		: FTerminalCommandStatus::Make(Txt(TEXT("TerminalsShipWorld.Status.On"), LOCTEXT("StatusOn", "ON")));
}

// =============================================================================================
// Doors
// =============================================================================================

UTerminalShipDoorHandler::UTerminalShipDoorHandler()
{
	Commands.AddTag(TerminalsShipWorldTags::Terminal_Command_Ship_Door);
}

FTerminalCommandResult UTerminalShipDoorHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	AShipDoor* Door = Cast<AShipDoor>(Context.LinkedActor);
	if (!Door)
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("Terminals.NotLinked"), LOCTEXT("NotLinked", "DEVICE NOT RESPONDING.")));
	}
	if (!Door->IsPowered())
	{
		return FTerminalCommandResult::Fail(Txt(TEXT("TerminalsShipWorld.Door.NoPower"), LOCTEXT("DoorNoPower", "DOOR MOTOR WITHOUT POWER.")));
	}
	if (Context.Command.Command.MatchesTagExact(TerminalsShipWorldTags::Terminal_Command_Ship_Door_Close))
	{
		Door->Close();
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsShipWorld.Door.Closed"), LOCTEXT("DoorClosed", "DOOR CLOSED.")));
	}
	Door->Open();
	return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsShipWorld.Door.Opened"), LOCTEXT("DoorOpened", "DOOR OPEN.")));
}

FTerminalCommandStatus UTerminalShipDoorHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const AShipDoor* Door = Cast<AShipDoor>(Context.LinkedActor);
	if (!Door)
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Offline"), LOCTEXT("Offline", "OFFLINE")), true);
	}
	if (!Door->IsPowered())
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("TerminalsShipWorld.Status.NoPower"), LOCTEXT("StatusNoPower", "NO POWER")), true);
	}
	if (Door->IsLocked())
	{
		return FTerminalCommandStatus::Make(Txt(TEXT("Terminals.Status.Locked"), LOCTEXT("StatusLocked", "LOCKED")));
	}
	return Door->IsOpen()
		? FTerminalCommandStatus::Make(Txt(TEXT("TerminalsShipWorld.Status.Open"), LOCTEXT("StatusOpen", "OPEN")))
		: FTerminalCommandStatus::Make(Txt(TEXT("TerminalsShipWorld.Status.Closed"), LOCTEXT("StatusClosed", "CLOSED")));
}

// =============================================================================================
// Incidents report
// =============================================================================================

UTerminalShipIncidentsHandler::UTerminalShipIncidentsHandler()
{
	Commands.AddTag(TerminalsShipWorldTags::Terminal_Command_Ship_Incidents);
}

FTerminalCommandResult UTerminalShipIncidentsHandler::Execute_Implementation(const FTerminalCommandContext& Context)
{
	const UIncidentManager* Incidents = GetIncidents(Context);
	if (!Incidents)
	{
		return FTerminalCommandResult::Fail();
	}
	const TArray<FShipIncidentDisplay> Entries = Incidents->GetDashboardEntries();
	if (Entries.Num() == 0)
	{
		return FTerminalCommandResult::Ok(Txt(TEXT("TerminalsShipWorld.NoIncident"), LOCTEXT("NoIncident", "ALL SYSTEMS NOMINAL.")));
	}
	FTerminalCommandResult Result;
	for (const FShipIncidentDisplay& Entry : Entries)
	{
		FText Severity;
		switch (Entry.Severity)
		{
		case EShipIncidentSeverity::Critical: Severity = Txt(TEXT("TerminalsShipWorld.Severity.Critical"), LOCTEXT("SevCritical", "CRITICAL")); break;
		case EShipIncidentSeverity::Major: Severity = Txt(TEXT("TerminalsShipWorld.Severity.Major"), LOCTEXT("SevMajor", "MAJOR")); break;
		default: Severity = Txt(TEXT("TerminalsShipWorld.Severity.Minor"), LOCTEXT("SevMinor", "MINOR")); break;
		}
		Result.Lines.Add(FText::Format(LOCTEXT("IncidentLine", "[{0}] {1} - {2}"), Severity, Entry.Title, Entry.ZoneName));
	}
	return Result;
}

FTerminalCommandStatus UTerminalShipIncidentsHandler::GetStatus_Implementation(const FTerminalCommandContext& Context) const
{
	const UIncidentManager* Incidents = GetIncidents(Context);
	const int32 Count = Incidents ? Incidents->GetActiveIncidents().Num() : 0;
	return Count > 0
		? FTerminalCommandStatus::Make(FText::Format(Txt(TEXT("TerminalsShipWorld.Status.Active"), LOCTEXT("StatusActive", "{0} ACTIVE")), FText::AsNumber(Count)), true)
		: FTerminalCommandStatus::Make(Txt(TEXT("TerminalsShipWorld.Status.Nominal"), LOCTEXT("StatusNominal", "NOMINAL")));
}

// =============================================================================================
// Bridge subsystem
// =============================================================================================

bool UTerminalsShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr;
	if (Terminals)
	{
		Handlers.Add(NewObject<UTerminalShipPowerHandler>(Terminals));
		Handlers.Add(NewObject<UTerminalShipDoorHandler>(Terminals));
		Handlers.Add(NewObject<UTerminalShipIncidentsHandler>(Terminals));
		for (UTerminalCommandHandler* Handler : Handlers)
		{
			Terminals->RegisterHandler(Handler);
		}
		RegisteredHandle = Terminals->OnTerminalRegistered.AddUObject(this, &UTerminalsShipWorldBridge::HandleTerminalRegistered);
		BoundTerminals = Terminals;
	}

	if (UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.AddDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentsRestored);
		BoundIncidentManager = IM;
	}
	Refresh();
}

void UTerminalsShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.RemoveDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &UTerminalsShipWorldBridge::HandleIncidentsRestored);
	}
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		for (UTerminalCommandHandler* Handler : Handlers)
		{
			Terminals->UnregisterHandler(Handler);
		}
		Terminals->OnTerminalRegistered.Remove(RegisteredHandle);
	}
	Handlers.Reset();
	BoundIncidentManager.Reset();
	BoundTerminals.Reset();
	Super::Deinitialize();
}

void UTerminalsShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	Refresh();
}

void UTerminalsShipWorldBridge::HandleIncidentsRestored()
{
	Refresh();
}

void UTerminalsShipWorldBridge::HandleTerminalRegistered(ATerminalActor* Terminal)
{
	if (Terminal && Terminal->GetWorld() == GetWorld())
	{
		RefreshTerminal(Terminal);
	}
}

void UTerminalsShipWorldBridge::Refresh()
{
	if (UTerminalSubsystem* Terminals = BoundTerminals.Get())
	{
		for (ATerminalActor* Terminal : Terminals->GetTerminals())
		{
			if (Terminal && Terminal->GetWorld() == GetWorld())
			{
				RefreshTerminal(Terminal);
			}
		}
	}
}

void UTerminalsShipWorldBridge::RefreshTerminal(ATerminalActor* Terminal) const
{
	const UIncidentManager* IM = BoundIncidentManager.Get();
	if (!IM || !Terminal)
	{
		return;
	}
	Terminal->SetPowered(!IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, Terminal->Zone, Terminal->Floor));

	const UTerminalsShipWorldSettings* Settings = GetDefault<UTerminalsShipWorldSettings>();
	bool bDisturbed = false;
	if (!Settings->InterferenceIncidents.IsEmpty())
	{
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			if (Incident.IncidentTag.MatchesAny(Settings->InterferenceIncidents)
				&& UIncidentManager::DoesIncidentAffect(Incident, FGameplayTag(), Terminal->Zone, Terminal->Floor))
			{
				bDisturbed = true;
				break;
			}
		}
	}
	Terminal->SetSignalSource(TEXT("ShipWorld"), bDisturbed ? Settings->InterferenceSignal : 1.f);
}

#undef LOCTEXT_NAMESPACE
