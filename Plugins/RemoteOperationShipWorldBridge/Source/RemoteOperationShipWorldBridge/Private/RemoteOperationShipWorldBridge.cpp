#include "RemoteOperationShipWorldBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayTagsManager.h"
#include "RemoteLinkPortComponent.h"
#include "RemoteRelayComponent.h"
#include "ShipWorldTags.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"

bool URemoteOperationShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URemoteOperationShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.AddDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentsRestored);
		BoundIncidentManager = IM;
	}
	// Actors begin play after the world subsystems: read the power once everything is in place.
	InWorld.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &URemoteOperationShipWorldBridge::Refresh));
}

void URemoteOperationShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentEscalated.RemoveDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &URemoteOperationShipWorldBridge::HandleIncidentsRestored);
	}
	BoundIncidentManager.Reset();
	SwitchedOff.Reset();
	Super::Deinitialize();
}

void URemoteOperationShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	Refresh();
}

void URemoteOperationShipWorldBridge::HandleIncidentsRestored()
{
	Refresh();
}

FGameplayTag URemoteOperationShipWorldBridge::FindActorZone(const AActor* Actor)
{
	if (!Actor)
	{
		return FGameplayTag();
	}
	static const FGameplayTag ZoneRoot = FGameplayTag::RequestGameplayTag(TEXT("Zone"), false);
	for (const FName& Name : Actor->Tags)
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, false);
		if (Tag.IsValid() && (!ZoneRoot.IsValid() || Tag.MatchesTag(ZoneRoot)))
		{
			return Tag;
		}
	}
	return FGameplayTag();
}

bool URemoteOperationShipWorldBridge::IsZonePowered(const UActorComponent* Component) const
{
	const UIncidentManager* IM = BoundIncidentManager.Get();
	const FGameplayTag Zone = Component ? FindActorZone(Component->GetOwner()) : FGameplayTag();
	if (!IM || !Zone.IsValid())
	{
		return true;
	}
	return !IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Power, Zone);
}

template <typename TComponent>
void URemoteOperationShipWorldBridge::RefreshAll()
{
	const UWorld* World = GetWorld();
	for (TObjectIterator<TComponent> It; It; ++It)
	{
		TComponent* Component = *It;
		if (!Component || Component->GetWorld() != World || !Component->IsRegistered())
		{
			continue;
		}
		const TWeakObjectPtr<UActorComponent> Key(Component);
		if (!IsZonePowered(Component))
		{
			if (Component->bPowered)
			{
				Component->SetPowered(false);
				SwitchedOff.Add(Key);
			}
		}
		else if (SwitchedOff.Remove(Key) > 0)
		{
			Component->SetPowered(true);
		}
	}
}

void URemoteOperationShipWorldBridge::Refresh()
{
	if (!BoundIncidentManager.IsValid())
	{
		return;
	}
	// Power changes are rare (incidents): a scan of the components is cheap enough here.
	RefreshAll<URemoteLinkPortComponent>();
	RefreshAll<URemoteRelayComponent>();
}
