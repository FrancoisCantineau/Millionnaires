#include "MissionShipWorldBridge.h"
#include "MissionShipWorldBridgeSettings.h"

#include "MissionRunSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "Map/Music/MusicBroadcastSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

bool UMissionShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	for (const TSoftObjectPtr<UMissionDefinition>& Soft : GetDefault<UMissionShipWorldBridgeSettings>()->IncidentMissions)
	{
		if (UMissionDefinition* Mission = Soft.LoadSynchronous())
		{
			LoadedIncidentMissions.AddUnique(Mission);
		}
	}

	if (UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Missions->OnMissionCue.AddDynamic(this, &UMissionShipWorldBridge::HandleMissionCue);
		Missions->OnMissionStateChanged.AddDynamic(this, &UMissionShipWorldBridge::HandleMissionStateChanged);
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		Incidents->OnIncidentTriggered.AddDynamic(this, &UMissionShipWorldBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.AddDynamic(this, &UMissionShipWorldBridge::HandleIncidentResolved);

		// Incidents that started before this level (they live on the game instance).
		for (const FShipIncident& Incident : Incidents->GetActiveIncidents())
		{
			HandleIncidentTriggered(Incident);
		}
	}
}

void UMissionShipWorldBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (UMissionRunSubsystem* Missions = World->GetSubsystem<UMissionRunSubsystem>())
		{
			Missions->OnMissionCue.RemoveDynamic(this, &UMissionShipWorldBridge::HandleMissionCue);
			Missions->OnMissionStateChanged.RemoveDynamic(this, &UMissionShipWorldBridge::HandleMissionStateChanged);
		}
	}
	UGameInstance* GameInstance = GetGameInstance();
	if (UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		Incidents->OnIncidentTriggered.RemoveDynamic(this, &UMissionShipWorldBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.RemoveDynamic(this, &UMissionShipWorldBridge::HandleIncidentResolved);
	}
	Super::Deinitialize();
}

bool UMissionShipWorldBridge::MissionFixes(const UMissionDefinition* Mission, const FShipIncident& Incident)
{
	if (!Mission || !Mission->LinkedIncidentTag.IsValid() || !Incident.IncidentTag.MatchesTag(Mission->LinkedIncidentTag))
	{
		return false;
	}
	return !Mission->LinkedZone.IsValid() || Incident.AffectedZone.MatchesTag(Mission->LinkedZone);
}

void UMissionShipWorldBridge::HandleIncidentTriggered(FShipIncident Incident)
{
	if (KnownIncidents.Contains(Incident.IncidentID))
	{
		return; // an escalation, not a new problem
	}
	KnownIncidents.Add(Incident.IncidentID);
	OfferOrStartFor(Incident);
}

void UMissionShipWorldBridge::OfferOrStartFor(const FShipIncident& Incident)
{
	UMissionRunSubsystem* Missions = GetWorld() ? GetWorld()->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return;
	}

	for (UMissionDefinition* Mission : LoadedIncidentMissions)
	{
		if (!MissionFixes(Mission, Incident))
		{
			continue;
		}
		if (Missions->IsMissionRunning() && Missions->GetActiveMission() == Mission)
		{
			continue; // already on it
		}
		if (!Missions->IsMissionRunning() && GetDefault<UMissionShipWorldBridgeSettings>()->bStartWhenIdle)
		{
			Missions->StartMission(Mission);
		}
		else
		{
			Missions->OfferMission(Mission);
		}
	}
}

void UMissionShipWorldBridge::HandleIncidentResolved(FShipIncident Incident)
{
	KnownIncidents.Remove(Incident.IncidentID);

	UMissionRunSubsystem* Missions = GetWorld() ? GetWorld()->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	UGameInstance* GameInstance = GetGameInstance();
	UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (!Missions || !Incidents)
	{
		return;
	}

	// An offer whose problem is gone everywhere leaves the dashboard.
	for (UMissionDefinition* Mission : Missions->GetOfferedMissions())
	{
		if (!MissionFixes(Mission, Incident))
		{
			continue;
		}
		bool bStillNeeded = false;
		for (const FShipIncident& Other : Incidents->GetActiveIncidents())
		{
			if (MissionFixes(Mission, Other))
			{
				bStillNeeded = true;
				break;
			}
		}
		if (!bStillNeeded)
		{
			Missions->WithdrawOffer(Mission);
		}
	}
}

void UMissionShipWorldBridge::HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState)
{
	if (NewState != EMissionRunState::Succeeded || !Mission || !Mission->LinkedIncidentTag.IsValid()
		|| !GetDefault<UMissionShipWorldBridgeSettings>()->bSuccessResolvesIncident)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		Incidents->ResolveIncidentsMatching(Mission->LinkedIncidentTag, Mission->LinkedZone, true);
	}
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
	if (Incidents && Zone.IsValid())
	{
		Incidents->CutPower(Zone); // already dark: no second cut
	}
}

void UMissionShipWorldBridge::RestorePowerInZone(FGameplayTag Zone)
{
	UGameInstance* GameInstance = GetGameInstance();
	UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (Incidents && Zone.IsValid())
	{
		Incidents->RestorePower(Zone, -1, true);
	}
}

UGameInstance* UMissionShipWorldBridge::GetGameInstance() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameInstance() : nullptr;
}
