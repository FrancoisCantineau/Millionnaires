#include "SurvivorsShipWorldBridge.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "SurvivorComponent.h"
#include "SurvivorIntercom.h"

bool USurvivorCondition_ZonePowered::IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const
{
	const UIncidentManager* Incidents = UIncidentManager::Get(Survivor);
	return !Incidents || !Zone.IsValid() || !Incidents->IsPowerCut(Zone, Floor);
}

bool USurvivorsShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USurvivorsShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &USurvivorsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &USurvivorsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.AddDynamic(this, &USurvivorsShipWorldBridge::HandleIncidentsRestored);
		BoundIncidentManager = IM;
	}
	Refresh();
}

void USurvivorsShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &USurvivorsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &USurvivorsShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentsRestored.RemoveDynamic(this, &USurvivorsShipWorldBridge::HandleIncidentsRestored);
	}
	BoundIncidentManager.Reset();
	Super::Deinitialize();
}

void USurvivorsShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	Refresh();
}

void USurvivorsShipWorldBridge::HandleIncidentsRestored()
{
	Refresh();
}

void USurvivorsShipWorldBridge::Refresh()
{
	UWorld* World = GetWorld();
	const UIncidentManager* IM = BoundIncidentManager.Get();
	if (!World || !IM)
	{
		return;
	}
	for (TActorIterator<ASurvivorIntercom> It(World); It; ++It)
	{
		if (It->Zone.IsValid())
		{
			It->SetMainsPower(!IM->IsPowerCut(It->Zone, -1));
		}
	}
}
