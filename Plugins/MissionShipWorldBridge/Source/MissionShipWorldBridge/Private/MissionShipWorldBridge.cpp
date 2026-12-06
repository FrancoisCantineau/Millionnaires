#include "MissionShipWorldBridge.h"

#include "MissionRunSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "ShipWorldTags.h"
#include "Map/Music/MusicBroadcastSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace MissionShipWorld
{
	// Native tags declared by ShipWorld (ShipWorldTags.h).
	static FGameplayTag PowerIncidentTag() { return ShipWorldTags::Incident_Power; }
	static FGameplayTag AffectsPower() { return ShipWorldTags::Incident_AffectsSystem_Power; }
	static FGameplayTag AffectsLight() { return ShipWorldTags::Incident_AffectsSystem_Light; }
	static FGameplayTag AffectsTransit() { return ShipWorldTags::Incident_AffectsSystem_Transit; }
	static FGameplayTag AffectsDoor() { return ShipWorldTags::Incident_AffectsSystem_Door; }
}

bool UMissionShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Missions->OnMissionCue.AddDynamic(this, &UMissionShipWorldBridge::HandleMissionCue);
	}
}

void UMissionShipWorldBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (UMissionRunSubsystem* Missions = World->GetSubsystem<UMissionRunSubsystem>())
		{
			Missions->OnMissionCue.RemoveDynamic(this, &UMissionShipWorldBridge::HandleMissionCue);
		}
	}
	Super::Deinitialize();
}

void UMissionShipWorldBridge::HandleMissionCue(UMissionDefinition* /*Mission*/, const FMissionCue& Cue)
{
	if (Cue.Voice)
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UMusicBroadcastSubsystem* Broadcast = GameInstance->GetSubsystem<UMusicBroadcastSubsystem>())
			{
				Broadcast->PlayOneShot(Cue.Voice, Cue.SpeakerZone);
			}
		}
	}

	if (Cue.PowerCutZone.IsValid())
	{
		CutPowerInZone(Cue.PowerCutZone);
	}

	if (Cue.PowerRestoreZone.IsValid())
	{
		RestorePowerInZone(Cue.PowerRestoreZone);
	}
}

void UMissionShipWorldBridge::CutPowerInZone(FGameplayTag Zone)
{
	UGameInstance* GameInstance = GetGameInstance();
	UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (!Incidents || !Zone.IsValid())
	{
		return;
	}

	// Already dark: don't stack a second incident.
	for (const FShipIncident& Existing : Incidents->GetActiveIncidentsInZone(Zone))
	{
		if (Existing.AffectedSystems.HasTagExact(MissionShipWorld::AffectsPower()))
		{
			return;
		}
	}

	FShipIncident Incident;
	Incident.IncidentTag = MissionShipWorld::PowerIncidentTag();
	Incident.AffectedZone = Zone;
	Incident.bHasDuration = false;
	for (const FGameplayTag& System : { MissionShipWorld::AffectsPower(), MissionShipWorld::AffectsLight(),
		MissionShipWorld::AffectsTransit(), MissionShipWorld::AffectsDoor() })
	{
		if (System.IsValid())
		{
			Incident.AffectedSystems.AddTag(System);
		}
	}
	Incidents->TriggerIncident(Incident);
}

void UMissionShipWorldBridge::RestorePowerInZone(FGameplayTag Zone)
{
	UGameInstance* GameInstance = GetGameInstance();
	UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (!Incidents || !Zone.IsValid())
	{
		return;
	}

	const FGameplayTag Power = MissionShipWorld::AffectsPower();
	for (const FShipIncident& Existing : Incidents->GetActiveIncidentsInZone(Zone))
	{
		if (Existing.AffectedSystems.HasTagExact(Power) || Existing.IncidentTag == MissionShipWorld::PowerIncidentTag())
		{
			Incidents->ResolveIncident(Existing.IncidentID);
		}
	}
}

UGameInstance* UMissionShipWorldBridge::GetGameInstance() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameInstance() : nullptr;
}
