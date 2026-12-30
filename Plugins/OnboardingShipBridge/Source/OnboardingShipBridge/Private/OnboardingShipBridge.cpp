#include "OnboardingShipBridge.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Map/Events/IncidentManager.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "OnboardingShipSettings.h"
#include "OnboardingTags.h"
#include "ShipWorldTags.h"

bool UOnboardingShipBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UOnboardingShipBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		TWeakObjectPtr<UOnboardingShipBridge> WeakThis(this);
		CueHandle = Bus->SubscribeNative(OnboardingTags::Event_Onboarding_Cue, this, [WeakThis](const FEventContext& Context)
		{
			if (const UOnboardingShipBridge* Self = WeakThis.Get())
			{
				Self->HandleCue(Context.Name);
			}
		});
	}
}

void UOnboardingShipBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(OnboardingTags::Event_Onboarding_Cue, CueHandle);
	}
	Super::Deinitialize();
}

void UOnboardingShipBridge::HandleCue(FName Cue) const
{
	UIncidentManager* Incidents = UIncidentManager::Get(this);
	UMissionRunSubsystem* Missions = GetWorld() ? GetWorld()->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	for (const FOnboardingShipCue& Entry : GetDefault<UOnboardingShipSettings>()->Cues)
	{
		if (Entry.Cue != Cue)
		{
			continue;
		}
		if (Incidents && Entry.RestorePowerZone.IsValid())
		{
			Incidents->RestorePower(Entry.RestorePowerZone);
		}
		if (Incidents && Entry.CutPowerZone.IsValid() && !Incidents->IsPowerCut(Entry.CutPowerZone))
		{
			if (Entry.CutSeconds > 0.f)
			{
				// The incident carries its own duration, so a save made in the dark still ends.
				FShipIncident Incident;
				Incident.IncidentTag = ShipWorldTags::Incident_Power;
				Incident.AffectedZone = Entry.CutPowerZone;
				Incident.bHasDuration = true;
				Incident.Duration = Entry.CutSeconds;
				Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Power);
				Incident.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Light);
				Incidents->TriggerIncident(Incident);
			}
			else
			{
				Incidents->CutPower(Entry.CutPowerZone);
			}
		}
		if (Missions && !Entry.OfferMission.IsNull())
		{
			Missions->OfferMission(Entry.OfferMission.LoadSynchronous());
		}
	}
}
