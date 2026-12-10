// Console commands to test gravity incidents without incident data assets.
//   ship.gravityfail Zone.Quarter.Deck2 minor   (unstable; major or critical = no gravity)
//   ship.gravityrestore Zone.Quarter.Deck2      (no argument = every gravity incident)

#include "ZeroGravityShipWorldTags.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Map/Events/IncidentManager.h"

#if !UE_BUILD_SHIPPING

namespace ZeroGravityShipWorldDebug
{
	static UIncidentManager* GetIncidents(UWorld* World)
	{
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	}

	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Orange, Message);
		}
		UE_LOG(LogTemp, Log, TEXT("[Gravity incidents] %s"), *Message);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GShipGravityFailCmd(
	TEXT("ship.gravityfail"),
	TEXT("ship.gravityfail <Zone tag | all> [minor | major | critical]: starts a gravity incident (minor = unstable, else no gravity)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIncidentManager* Incidents = ZeroGravityShipWorldDebug::GetIncidents(World);
		if (!Incidents || Args.Num() < 1)
		{
			ZeroGravityShipWorldDebug::Print(TEXT("Usage: ship.gravityfail <Zone tag | all> [minor | major | critical]"));
			return;
		}

		FGameplayTag Zone;
		if (!Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			Zone = FGameplayTag::RequestGameplayTag(FName(*Args[0]), false);
			if (!Zone.IsValid())
			{
				ZeroGravityShipWorldDebug::Print(FString::Printf(TEXT("Unknown zone tag %s"), *Args[0]));
				return;
			}
		}

		EShipIncidentSeverity Severity = EShipIncidentSeverity::Major;
		if (Args.Num() > 1)
		{
			if (Args[1].Equals(TEXT("minor"), ESearchCase::IgnoreCase)) { Severity = EShipIncidentSeverity::Minor; }
			else if (Args[1].Equals(TEXT("critical"), ESearchCase::IgnoreCase)) { Severity = EShipIncidentSeverity::Critical; }
		}

		FShipIncident Incident;
		Incident.IncidentTag = ZeroGravityShipWorldTags::Incident_Gravity;
		Incident.AffectedZone = Zone;
		Incident.AffectedSystems.AddTag(ZeroGravityShipWorldTags::Incident_AffectsSystem_Gravity);
		Incident.Severity = Severity;
		Incidents->TriggerIncident(Incident);
		ZeroGravityShipWorldDebug::Print(FString::Printf(TEXT("Gravity incident in %s (%s)"),
			Zone.IsValid() ? *Zone.ToString() : TEXT("the whole ship"), *UEnum::GetValueAsString(Severity)));
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipGravityRestoreCmd(
	TEXT("ship.gravityrestore"),
	TEXT("ship.gravityrestore [Zone tag]: resolves the gravity incidents of that zone and its sub-zones (no argument = all)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UIncidentManager* Incidents = ZeroGravityShipWorldDebug::GetIncidents(World);
		if (!Incidents)
		{
			return;
		}
		const FGameplayTag Zone = Args.Num() > 0 ? FGameplayTag::RequestGameplayTag(FName(*Args[0]), false) : FGameplayTag();
		int32 Resolved = 0;
		if (Zone.IsValid())
		{
			Resolved = Incidents->ResolveIncidentsMatching(ZeroGravityShipWorldTags::Incident_Gravity, Zone, true);
		}
		else
		{
			TArray<FGuid> Ids;
			for (const FShipIncident& Incident : Incidents->GetActiveIncidents())
			{
				if (Incident.AffectedSystems.HasTag(ZeroGravityShipWorldTags::Incident_AffectsSystem_Gravity))
				{
					Ids.Add(Incident.IncidentID);
				}
			}
			for (const FGuid& Id : Ids)
			{
				Incidents->ResolveIncident(Id);
			}
			Resolved = Ids.Num();
		}
		ZeroGravityShipWorldDebug::Print(FString::Printf(TEXT("%d gravity incident(s) resolved"), Resolved));
	}));

#endif
