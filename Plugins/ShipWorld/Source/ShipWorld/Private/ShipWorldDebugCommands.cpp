// Console commands to test power cuts without a mission (not in shipping builds).
//   ship.powercut Zone.Quarter            whole crew quarters
//   ship.powercut Zone.Quarter.Deck2      one deck (sub-zone)
//   ship.powercut Zone.Quarter 2          lamps / doors of Zone.Quarter whose Floor is 2
//   ship.powerrestore [Zone] [floor]      no argument = everything
//   ship.incidents                        lists active incidents

#include "ShipWorldModule.h"
#include "ShipWorldTags.h"
#include "Map/Events/IncidentManager.h"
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
		FShipIncident Incident;
		Incident.IncidentTag = ShipWorldTags::Incident_Power;
		Incident.AffectedZone = Zone;
		Incident.AffectedFloor = Floor;
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Power);
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Light);
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Transit);
		Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Door);
		IM->TriggerIncident(Incident);
		ShipWorldDebug::Print(FString::Printf(TEXT("Power cut: %s floor %d"), *Zone.ToString(), Floor));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipPowerRestoreCmd(
	TEXT("ship.powerrestore"),
	TEXT("ship.powerrestore [Zone tag] [floor]: resolves power cuts made on exactly that zone / floor; no argument = all incidents."),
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
		int32 Count = 0;
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			if (Incident.AffectedZone == Zone && Incident.AffectedFloor == Floor
				&& Incident.AffectedSystems.HasTagExact(ShipWorldTags::Incident_AffectsSystem_Power))
			{
				IM->ResolveIncident(Incident.IncidentID);
				++Count;
			}
		}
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
			ShipWorldDebug::Print(FString::Printf(TEXT("  %s zone %s floor %d systems %s"), *Incident.IncidentTag.ToString(),
				*Incident.AffectedZone.ToString(), Incident.AffectedFloor, *Incident.AffectedSystems.ToStringSimple()));
		}
	}));

#endif
