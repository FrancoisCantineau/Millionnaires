#include "ZeroGravityShipWorldBridge.h"

#include "ZeroGravityShipWorldTags.h"
#include "ZeroGravitySubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

const FName UZeroGravityShipWorldBridge::RequestSource(TEXT("ShipWorld.Incidents"));

bool UZeroGravityShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UZeroGravityShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.AddDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentsRestored);
		BoundIncidentManager = IM;
	}
	Refresh();
}

void UZeroGravityShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.RemoveDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &UZeroGravityShipWorldBridge::HandleIncidentsRestored);
	}
	BoundIncidentManager.Reset();
	Super::Deinitialize();
}

void UZeroGravityShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	// Overlapping incidents: always re-evaluate against all active ones.
	Refresh();
}

void UZeroGravityShipWorldBridge::HandleIncidentsRestored()
{
	Refresh();
}

EZeroGravityState UZeroGravityShipWorldBridge::StateForSeverity(EShipIncidentSeverity Severity)
{
	return Severity == EShipIncidentSeverity::Minor ? EZeroGravityState::Unstable : EZeroGravityState::Off;
}

void UZeroGravityShipWorldBridge::Refresh()
{
	const UIncidentManager* IM = BoundIncidentManager.Get();
	UZeroGravitySubsystem* Gravity = GetWorld() ? GetWorld()->GetSubsystem<UZeroGravitySubsystem>() : nullptr;
	if (!Gravity)
	{
		return;
	}

	// Worst state wanted per zone. The resolved incident is already gone from the active list.
	TMap<FGameplayTag, EZeroGravityState> Wanted;
	if (IM)
	{
		for (const FShipIncident& Incident : IM->GetActiveIncidents())
		{
			if (Incident.bIsResolved || !Incident.AffectedSystems.HasTag(ZeroGravityShipWorldTags::Incident_AffectsSystem_Gravity))
			{
				continue;
			}
			const EZeroGravityState State = StateForSeverity(Incident.Severity);
			EZeroGravityState& Entry = Wanted.FindOrAdd(Incident.AffectedZone, EZeroGravityState::Normal);
			if (static_cast<uint8>(State) > static_cast<uint8>(Entry))
			{
				Entry = State;
			}
		}
	}

	for (const TPair<FGameplayTag, EZeroGravityState>& Applied : AppliedStates)
	{
		if (!Wanted.Contains(Applied.Key))
		{
			Gravity->ClearAreaState(Applied.Key, RequestSource);
		}
	}
	for (const TPair<FGameplayTag, EZeroGravityState>& Entry : Wanted)
	{
		Gravity->SetAreaState(Entry.Key, Entry.Value, RequestSource);
	}
	AppliedStates = MoveTemp(Wanted);
}
