#include "MissionShipWorldBridge.h"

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
