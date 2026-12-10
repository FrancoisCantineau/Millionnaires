#include "MetroShipWorldBridge.h"
#include "MetroLineComponent.h"
#include "ShipWorldTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UObject/UObjectIterator.h"

bool UMetroShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMetroShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UIncidentManager* IM = GetIncidentManager())
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UMetroShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UMetroShipWorldBridge::HandleIncidentChanged);
		BoundIncidentManager = IM;
	}

	LineBeginPlayHandle = UMetroLineComponent::OnLineBeginPlay.AddUObject(this, &UMetroShipWorldBridge::HandleLineBeginPlay);

	// Lines that began play before this subsystem.
	RefreshAllLines();
}

void UMetroShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UMetroShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UMetroShipWorldBridge::HandleIncidentChanged);
	}
	BoundIncidentManager.Reset();

	UMetroLineComponent::OnLineBeginPlay.Remove(LineBeginPlayHandle);
	LineBeginPlayHandle.Reset();

	Super::Deinitialize();
}

void UMetroShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	// Overlapping incidents (deck + whole zone) are handled by re-evaluating against all
	// active incidents rather than toggling on this one.
	RefreshAllLines();
}

void UMetroShipWorldBridge::HandleLineBeginPlay(UMetroLineComponent* Line)
{
	if (Line && Line->GetWorld() == GetWorld())
	{
		RefreshLine(Line);
	}
}

void UMetroShipWorldBridge::RefreshLine(UMetroLineComponent* Line) const
{
	const UIncidentManager* IM = BoundIncidentManager.Get();
	if (!Line || !IM)
	{
		return;
	}

	// Own hold reason: a quest or a Blueprint holding the line is not released by an incident ending.
	static const FName Reason(TEXT("ShipIncidents"));
	if (IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Transit, Line->ZoneType))
	{
		Line->HoldLine(Reason);
	}
	else
	{
		Line->ReleaseLine(Reason);
	}
}

void UMetroShipWorldBridge::RefreshAllLines() const
{
	const UWorld* World = GetWorld();
	for (TObjectIterator<UMetroLineComponent> It; It; ++It)
	{
		UMetroLineComponent* Line = *It;
		if (IsValid(Line) && Line->GetWorld() == World && Line->HasBegunPlay())
		{
			RefreshLine(Line);
		}
	}
}

UIncidentManager* UMetroShipWorldBridge::GetIncidentManager() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
}
