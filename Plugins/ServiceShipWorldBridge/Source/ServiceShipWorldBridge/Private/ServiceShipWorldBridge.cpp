#include "ServiceShipWorldBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceSubsystem.h"
#include "TimerManager.h"

bool UServiceShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UServiceShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		// Escalations fire Triggered again: these three cover every change.
		IM->OnIncidentTriggered.AddDynamic(this, &UServiceShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UServiceShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddDynamic(this, &UServiceShipWorldBridge::HandleIncidentsRestored);
		BoundIncidentManager = IM;
	}
	if (UServiceSubsystem* Service = InWorld.GetSubsystem<UServiceSubsystem>())
	{
		TWeakObjectPtr<UServiceShipWorldBridge> WeakThis(this);
		RegisteredHandle = Service->OnAutomatonRegistered.AddLambda([WeakThis](UServiceAutomatonComponent* Automaton)
		{
			if (const UServiceShipWorldBridge* Self = WeakThis.Get())
			{
				Self->Apply(Automaton);
			}
		});
	}
	InWorld.GetTimerManager().SetTimer(TrackingTimer, this, &UServiceShipWorldBridge::RefreshTracking, 1.f, true);
	RefreshAll();
}

void UServiceShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UServiceShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UServiceShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &UServiceShipWorldBridge::HandleIncidentsRestored);
	}
	BoundIncidentManager.Reset();
	if (UWorld* World = GetWorld())
	{
		if (UServiceSubsystem* Service = World->GetSubsystem<UServiceSubsystem>())
		{
			Service->OnAutomatonRegistered.Remove(RegisteredHandle);
		}
		World->GetTimerManager().ClearTimer(TrackingTimer);
	}
	RegisteredHandle.Reset();
	Super::Deinitialize();
}

void UServiceShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	RefreshAll();
}

void UServiceShipWorldBridge::HandleIncidentsRestored()
{
	RefreshAll();
}

void UServiceShipWorldBridge::RefreshTracking()
{
	RefreshAll(/*bOnlyTracking*/ true);
}

void UServiceShipWorldBridge::RefreshAll(bool bOnlyTracking)
{
	const UServiceSubsystem* Service = UServiceSubsystem::Get(this);
	if (!Service)
	{
		return;
	}
	for (UServiceAutomatonComponent* Automaton : Service->GetAutomata())
	{
		if (!bOnlyTracking || Automaton->bTrackZoneFromLocation)
		{
			Apply(Automaton);
		}
	}
}

void UServiceShipWorldBridge::Apply(UServiceAutomatonComponent* Automaton) const
{
	const UIncidentManager* IM = BoundIncidentManager.Get();
	if (!Automaton || !IM)
	{
		return;
	}
	const FGameplayTag Zone = Automaton->GetCurrentPowerZone();
	Automaton->SetMainsPower(!Zone.IsValid() || !IM->IsPowerCut(Zone, Automaton->PowerFloor));
}
