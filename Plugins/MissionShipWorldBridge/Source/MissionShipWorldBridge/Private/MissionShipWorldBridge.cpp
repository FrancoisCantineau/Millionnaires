#include "MissionShipWorldBridge.h"
#include "MissionShipWorldBridgeSettings.h"

#include "MissionRunSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "Map/Music/MusicBroadcastSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogMissionShipWorld, Log, All);

bool UMissionShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	SaveEntry.Start(*this, TEXT("MissionIncidents"));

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
		Missions->OnOffersChanged.AddDynamic(this, &UMissionShipWorldBridge::HandleOffersChanged);
		PlacedHandle = Missions->OnObjectivesPlaced.AddUObject(this, &UMissionShipWorldBridge::RequestReconcile);
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		Incidents->OnIncidentTriggered.AddDynamic(this, &UMissionShipWorldBridge::HandleIncidentTriggered);
		Incidents->OnIncidentResolved.AddDynamic(this, &UMissionShipWorldBridge::HandleIncidentResolved);

	}

	// Incidents that started before this level (they live on the game instance). Next frame: the
	// mission areas of the level must know where the player is first.
	RequestReconcile();
}

void UMissionShipWorldBridge::Deinitialize()
{
	SaveEntry.Stop();
	if (UWorld* World = GetWorld())
	{
		if (UMissionRunSubsystem* Missions = World->GetSubsystem<UMissionRunSubsystem>())
		{
			Missions->OnMissionCue.RemoveDynamic(this, &UMissionShipWorldBridge::HandleMissionCue);
			Missions->OnMissionStateChanged.RemoveDynamic(this, &UMissionShipWorldBridge::HandleMissionStateChanged);
			Missions->OnOffersChanged.RemoveDynamic(this, &UMissionShipWorldBridge::HandleOffersChanged);
			Missions->OnObjectivesPlaced.Remove(PlacedHandle);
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

FInstancedStruct UMissionShipWorldBridge::CaptureState_Implementation() const
{
	FMissionIncidentsSaveData Data;
	const auto Write = [](const TSet<TObjectPtr<UMissionDefinition>>& Missions, TArray<TSoftObjectPtr<UMissionDefinition>>& Out)
	{
		for (const TObjectPtr<UMissionDefinition>& Mission : Missions)
		{
			Out.Add(Mission.Get());
		}
	};
	Write(NeededMissions, Data.Needed);
	Write(EndedMissions, Data.Ended);
	Write(DoneMissions, Data.Done);
	return FInstancedStruct::Make(Data);
}

void UMissionShipWorldBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FMissionIncidentsSaveData* Data = InState.GetPtr<FMissionIncidentsSaveData>();
	if (!Data)
	{
		return;
	}
	const auto Read = [](const TArray<TSoftObjectPtr<UMissionDefinition>>& Missions, TSet<TObjectPtr<UMissionDefinition>>& Out)
	{
		Out.Reset();
		for (const TSoftObjectPtr<UMissionDefinition>& Soft : Missions)
		{
			if (UMissionDefinition* Mission = Soft.LoadSynchronous())
			{
				Out.Add(Mission);
			}
		}
	};
	Read(Data->Needed, NeededMissions);
	Read(Data->Ended, EndedMissions);
	Read(Data->Done, DoneMissions);
	RequestReconcile();
}

bool UMissionShipWorldBridge::MissionFixes(const UMissionDefinition* Mission, const FShipIncident& Incident)
{
	if (!Mission || !Mission->LinkedIncidentTag.IsValid() || !Incident.IncidentTag.MatchesTag(Mission->LinkedIncidentTag))
	{
		return false;
	}
	if (Mission->LinkedSystem.IsValid() && !Incident.AffectedSystems.HasTag(Mission->LinkedSystem))
	{
		return false; // not that bad yet: an escalation is announced again, and looked at again
	}
	return !Mission->LinkedZone.IsValid() || Incident.AffectedZone.MatchesTag(Mission->LinkedZone);
}

void UMissionShipWorldBridge::HandleIncidentTriggered(FShipIncident /*Incident*/)
{
	RequestReconcile();
}

void UMissionShipWorldBridge::HandleIncidentResolved(FShipIncident /*Incident*/)
{
	RequestReconcile();
}

void UMissionShipWorldBridge::HandleOffersChanged()
{
	RequestReconcile();
}

void UMissionShipWorldBridge::RequestReconcile()
{
	UWorld* World = GetWorld();
	if (World && !bReconcileRequested)
	{
		bReconcileRequested = true;
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bReconcileRequested = false;
			Reconcile();
		}));
	}
}

void UMissionShipWorldBridge::Reconcile()
{
	UMissionRunSubsystem* Missions = GetWorld() ? GetWorld()->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	UGameInstance* GameInstance = GetGameInstance();
	UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (!Missions || !Incidents)
	{
		return;
	}

	const TArray<FShipIncident> Active = Incidents->GetActiveIncidents();
	const bool bStartWhenIdle = GetDefault<UMissionShipWorldBridgeSettings>()->bStartWhenIdle;
	const bool bOnlyPlaced = GetDefault<UMissionShipWorldBridgeSettings>()->bOnlyPlacedMissions;

	for (UMissionDefinition* Mission : LoadedIncidentMissions)
	{
		const bool bNeeded = Active.ContainsByPredicate([Mission](const FShipIncident& Incident) { return MissionFixes(Mission, Incident); });
		const bool bRunning = Missions->IsMissionRunning() && Missions->GetActiveMission() == Mission;

		if (bNeeded)
		{
			NeededMissions.Add(Mission);
			if (bRunning || Missions->IsMissionOffered(Mission) || DoneMissions.Contains(Mission))
			{
				continue;
			}
			if (bOnlyPlaced && !Missions->AreObjectivesPlaced(Mission))
			{
				if (!ReportedMissing.Contains(Mission))
				{
					ReportedMissing.Add(Mission);
					UE_LOG(LogMissionShipWorld, Warning, TEXT("Mission %s not offered: its objectives are not in this level (Mission Objective components)."), *Mission->GetName());
				}
				continue;
			}
			if (bStartWhenIdle && !Missions->IsMissionRunning() && !EndedMissions.Contains(Mission))
			{
				Missions->StartMission(Mission);
			}
			else
			{
				Missions->OfferMission(Mission);
			}
			continue;
		}

		// The problem is gone (or never was: a mission started by hand is left alone).
		EndedMissions.Remove(Mission);
		DoneMissions.Remove(Mission);
		if (NeededMissions.Remove(Mission) == 0)
		{
			continue;
		}
		Missions->WithdrawOffer(Mission);
		if (bRunning && Mission->bEndsWithIncident)
		{
			Missions->ResolveMissionExternally();
		}
	}
}

void UMissionShipWorldBridge::HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState)
{
	if (Mission && NewState == EMissionRunState::Returning && Mission->bObjectivesEndIncident)
	{
		ResolveLinkedIncidents(Mission); // the mission itself goes on: the way back is left
		return;
	}
	const bool bSucceeded = NewState == EMissionRunState::Succeeded;
	if (!Mission || !(bSucceeded || NewState == EMissionRunState::Failed || NewState == EMissionRunState::Aborted))
	{
		return;
	}
	// Ended when the objectives were done (above). What broke there since then is a new problem: not fixed by the
	// walk back, and the mission is needed again.
	const bool bAlreadyEnded = bSucceeded && Mission->bObjectivesEndIncident;
	const bool bResolves = bSucceeded && !bAlreadyEnded && Mission->LinkedIncidentTag.IsValid() && GetDefault<UMissionShipWorldBridgeSettings>()->bSuccessResolvesIncident;
	if (!bResolves && !bAlreadyEnded && LoadedIncidentMissions.Contains(Mission))
	{
		(bSucceeded ? DoneMissions : EndedMissions).Add(Mission);
	}
	// Failed or dropped: back on the dashboard while the problem lasts.
	RequestReconcile();

	if (bResolves)
	{
		ResolveLinkedIncidents(Mission);
	}
}

void UMissionShipWorldBridge::ResolveLinkedIncidents(const UMissionDefinition* Mission) const
{
	UGameInstance* GameInstance = GetGameInstance();
	UIncidentManager* Incidents = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (Incidents && Mission->LinkedIncidentTag.IsValid())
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
