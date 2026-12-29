// Console commands to test power cuts without a mission (not in shipping builds).
//   ship.powercut Zone.Quarter            whole crew quarters
//   ship.powercut Zone.Quarter.Deck2      one deck (sub-zone)
//   ship.powercut Zone.Quarter 2          lamps / doors of Zone.Quarter whose Floor is 2
//   ship.powerrestore [Zone] [floor]      no argument = everything
//   ship.incidents                        lists active incidents
//   ship.incident <DefinitionPath> <Zone> [floor]   starts an incident from data
//   ship.escalate                         applies the next escalation step of every incident
//   ship.randomincident                   the incident director starts a random problem now
//   ship.save / ship.load                 saves the game / reopens the saved level and puts it back
//   ship.newgame [level]                  starts from scratch (the save stays until the next one)
//   ship.saveinfo                         level and date of the save

#include "ShipWorldModule.h"
#include "ShipWorldTags.h"
#include "Map/Events/IncidentManager.h"
#include "Map/Events/IncidentDefinition.h"
#include "Map/Events/IncidentDirector.h"
#include "Core/SaveFrameworkSubsystem.h"
#include "System/MillionnaireSaveManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace ShipWorldDebug
{
	static UIncidentManager* Get(UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
	}

	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Orange, Message);
		}
		UE_LOG(LogShipWorld, Log, TEXT("[Ship] %s"), *Message);
	}

	static void Parse(const TArray<FString>& Args, FGameplayTag& OutZone, int32& OutFloor)
	{
		OutZone = Args.Num() > 0 ? FGameplayTag::RequestGameplayTag(FName(*Args[0]), false) : FGameplayTag();
		OutFloor = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : -1;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GShipPowerCutCmd(
	TEXT("ship.powercut"),
	TEXT("ship.powercut <Zone tag> [floor]: cuts power (lights, speakers, doors, elevators, metro)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIncidentManager* IM = ShipWorldDebug::Get(World);
		FGameplayTag Zone;
		int32 Floor;
		ShipWorldDebug::Parse(Args, Zone, Floor);
		if (!IM || !Zone.IsValid())
		{
			ShipWorldDebug::Print(TEXT("Usage: ship.powercut Zone.Quarter [floor] (unknown tag?)"));
			return;
		}
		IM->CutPower(Zone, Floor);
		ShipWorldDebug::Print(FString::Printf(TEXT("Power cut: %s floor %d"), *Zone.ToString(), Floor));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipPowerRestoreCmd(
	TEXT("ship.powerrestore"),
	TEXT("ship.powerrestore [Zone tag] [floor]: ends the power cuts of that zone and its sub-zones (floor -1 = any); no argument = all incidents."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIncidentManager* IM = ShipWorldDebug::Get(World);
		if (!IM)
		{
			return;
		}
		if (Args.Num() == 0)
		{
			IM->ResolveAllIncidents();
			ShipWorldDebug::Print(TEXT("All incidents resolved."));
			return;
		}
		FGameplayTag Zone;
		int32 Floor;
		ShipWorldDebug::Parse(Args, Zone, Floor);
		const int32 Count = IM->RestorePower(Zone, Floor, true);
		ShipWorldDebug::Print(FString::Printf(TEXT("Restored %d cut(s) on %s floor %d"), Count, *Zone.ToString(), Floor));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipIncidentsCmd(
	TEXT("ship.incidents"),
	TEXT("ship.incidents: lists active ship incidents."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		UIncidentManager* IM = ShipWorldDebug::Get(World);
		if (!IM)
		{
			return;
		}
		const TArray<FShipIncident> Active = IM->GetActiveIncidents();
		ShipWorldDebug::Print(FString::Printf(TEXT("%d active incident(s)"), Active.Num()));
		for (const FShipIncident& Incident : Active)
		{
			const FShipIncidentDisplay Display = IM->MakeDisplay(Incident);
			ShipWorldDebug::Print(FString::Printf(TEXT("  %s zone %s floor %d severity %d step %d age %.0fs next %.0fs systems %s"),
				*Incident.IncidentTag.ToString(), *Incident.AffectedZone.ToString(), Incident.AffectedFloor,
				static_cast<int32>(Incident.Severity), Incident.EscalationStage, Display.AgeSeconds, Display.SecondsToNextEscalation,
				*Incident.AffectedSystems.ToStringSimple()));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipIncidentCmd(
	TEXT("ship.incident"),
	TEXT("ship.incident <IncidentDefinition path> <Zone tag> [floor]: starts an incident from data."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIncidentManager* IM = ShipWorldDebug::Get(World);
		if (!IM || Args.Num() < 2)
		{
			ShipWorldDebug::Print(TEXT("Usage: ship.incident /Game/Path/DA_Incident.DA_Incident Zone.Quarter [floor]"));
			return;
		}
		UIncidentDefinition* Definition = LoadObject<UIncidentDefinition>(nullptr, *Args[0]);
		const FGameplayTag Zone = FGameplayTag::RequestGameplayTag(FName(*Args[1]), false);
		const int32 Floor = Args.Num() > 2 ? FCString::Atoi(*Args[2]) : -1;
		if (!Definition)
		{
			ShipWorldDebug::Print(FString::Printf(TEXT("No IncidentDefinition at %s"), *Args[0]));
			return;
		}
		IM->TriggerIncidentFromDefinition(Definition, Zone, Floor);
		ShipWorldDebug::Print(FString::Printf(TEXT("Incident %s started in %s"), *Definition->GetName(), *Zone.ToString()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipEscalateCmd(
	TEXT("ship.escalate"),
	TEXT("ship.escalate: applies the next escalation step of every active incident."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		UIncidentManager* IM = ShipWorldDebug::Get(World);
		if (!IM)
		{
			return;
		}
		int32 Count = 0;
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			Count += IM->EscalateIncident(Incident.IncidentID) ? 1 : 0;
		}
		ShipWorldDebug::Print(FString::Printf(TEXT("%d incident(s) escalated."), Count));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipRandomIncidentCmd(
	TEXT("ship.randomincident"),
	TEXT("The incident director starts a random problem now (Project Settings > Ship World > Incidents|Random)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		UIncidentDirector* Director = World ? World->GetSubsystem<UIncidentDirector>() : nullptr;
		ShipWorldDebug::Print(Director && Director->TriggerRandomIncident() ? TEXT("Random incident started.") : TEXT("No random incident (list empty, limits or no zone)."));
	}));

namespace ShipWorldDebug
{
	static UMillionnaireSaveManager* GetSaves(UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UMillionnaireSaveManager>() : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GShipSaveCmd(
	TEXT("ship.save"),
	TEXT("Saves the whole game now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMillionnaireSaveManager* Saves = ShipWorldDebug::GetSaves(World);
		const USaveFrameworkSubsystem* Framework = Saves ? Saves->GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>() : nullptr;
		if (!Framework)
		{
			return;
		}
		FString Refusal;
		if (!Framework->CanSaveNow(Refusal))
		{
			ShipWorldDebug::Print(FString::Printf(TEXT("Not saved: %s"), *Refusal));
			return;
		}
		Saves->SaveAll();
		ShipWorldDebug::Print(TEXT("Saved (details in the log, LogSaveFramework)"));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipLoadCmd(
	TEXT("ship.load"),
	TEXT("Reopens the level of the save and puts the whole game back as it was."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMillionnaireSaveManager* Saves = ShipWorldDebug::GetSaves(World);
		if (Saves && !Saves->ContinueGame())
		{
			ShipWorldDebug::Print(TEXT("No save to load"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipNewGameCmd(
	TEXT("ship.newgame"),
	TEXT("ship.newgame [level]: starts from scratch in a level (default: this one)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UMillionnaireSaveManager* Saves = ShipWorldDebug::GetSaves(World))
		{
			Saves->NewGame(Args.Num() > 0 ? Args[0] : FString());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipSaveInfoCmd(
	TEXT("ship.saveinfo"),
	TEXT("Level and date of the save."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UMillionnaireSaveManager* Saves = ShipWorldDebug::GetSaves(World);
		const USaveFrameworkSubsystem* Framework = Saves ? Saves->GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>() : nullptr;
		FString Level;
		FDateTime Date;
		if (Framework && Framework->GetSaveInfo(UMillionnaireSaveManager::ShipSlotName, Level, Date))
		{
			ShipWorldDebug::Print(FString::Printf(TEXT("Save: %s, %s UTC"), Level.IsEmpty() ? TEXT("unknown level") : *Level, *Date.ToString()));
		}
		else
		{
			ShipWorldDebug::Print(TEXT("No save"));
		}
	}));

#endif
