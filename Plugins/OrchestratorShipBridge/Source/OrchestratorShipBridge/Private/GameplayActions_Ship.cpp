#include "GameplayActions_Ship.h"

#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Map/Events/IncidentDefinition.h"
#include "Map/Events/IncidentManager.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogOrchestratorShip, Log, All);

namespace OrchestratorShip
{
	static const AActor* ContextActor(const FEventContext& Context)
	{
		return Context.Sender.IsValid() ? Context.Sender.Get() : Context.Instigator.Get();
	}
}

void UGameplayAction_TriggerIncident::Execute_Implementation(const FEventContext& Context)
{
	UIncidentManager* Manager = UIncidentManager::Get(OrchestratorShip::ContextActor(Context));
	if (!Manager || !Definition)
	{
		UE_LOG(LogOrchestratorShip, Warning, TEXT("Trigger Incident: no incident manager or no definition."));
		return;
	}
	Manager->TriggerIncidentFromDefinition(Definition, Zone, Floor);
}

void UGameplayAction_ResolveIncidents::Execute_Implementation(const FEventContext& Context)
{
	if (UIncidentManager* Manager = UIncidentManager::Get(OrchestratorShip::ContextActor(Context)))
	{
		Manager->ResolveIncidentsMatching(IncidentTag, Zone, bIncludeSubZones);
	}
}

void UGameplayAction_SetPower::Execute_Implementation(const FEventContext& Context)
{
	UIncidentManager* Manager = UIncidentManager::Get(OrchestratorShip::ContextActor(Context));
	if (!Manager)
	{
		return;
	}
	if (bPowerOn)
	{
		Manager->RestorePower(Zone, Floor, true);
	}
	else
	{
		Manager->CutPower(Zone, Floor);
	}
}

void UGameplayAction_Mission::Execute_Implementation(const FEventContext& Context)
{
	const AActor* Actor = OrchestratorShip::ContextActor(Context);
	UWorld* World = Actor ? Actor->GetWorld() : nullptr;
	UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	if (!Missions || !Mission)
	{
		UE_LOG(LogOrchestratorShip, Warning, TEXT("Mission action: no mission subsystem or no mission."));
		return;
	}
	if (bStartNow)
	{
		Missions->StartMission(Mission);
	}
	else
	{
		Missions->OfferMission(Mission);
	}
}

#if WITH_EDITOR
FString UGameplayAction_TriggerIncident::GetEditorSummary() const
{
	return FString::Printf(TEXT("Incident %s in %s"), *GetNameSafe(Definition), *Zone.ToString());
}

FString UGameplayAction_ResolveIncidents::GetEditorSummary() const
{
	return FString::Printf(TEXT("Resolve %s in %s"), IncidentTag.IsValid() ? *IncidentTag.ToString() : TEXT("all incidents"),
		Zone.IsValid() ? *Zone.ToString() : TEXT("the ship"));
}

FString UGameplayAction_SetPower::GetEditorSummary() const
{
	return FString::Printf(TEXT("%s power in %s"), bPowerOn ? TEXT("Restore") : TEXT("Cut"), *Zone.ToString());
}

FString UGameplayAction_Mission::GetEditorSummary() const
{
	return FString::Printf(TEXT("%s mission %s"), bStartNow ? TEXT("Start") : TEXT("Offer"), *GetNameSafe(Mission));
}
#endif
