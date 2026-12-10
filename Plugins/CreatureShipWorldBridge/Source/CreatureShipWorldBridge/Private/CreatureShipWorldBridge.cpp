#include "CreatureShipWorldBridge.h"
#include "CreatureAITags.h"
#include "CreatureBrainComponent.h"
#include "CreatureTerritoryVolume.h"
#include "Director/CreatureDirectorSubsystem.h"
#include "ShipWorldTags.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	const FName PowerCutBoostKey(TEXT("ShipWorld.DarkTerritories"));
}

bool UCreatureShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCreatureShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr)
	{
		IM->OnIncidentTriggered.AddDynamic(this, &UCreatureShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.AddDynamic(this, &UCreatureShipWorldBridge::HandleIncidentChanged);
		BoundIncidentManager = IM;
	}
	Refresh();
}

void UCreatureShipWorldBridge::Deinitialize()
{
	if (UIncidentManager* IM = BoundIncidentManager.Get())
	{
		IM->OnIncidentTriggered.RemoveDynamic(this, &UCreatureShipWorldBridge::HandleIncidentChanged);
		IM->OnIncidentResolved.RemoveDynamic(this, &UCreatureShipWorldBridge::HandleIncidentChanged);
	}
	BoundIncidentManager.Reset();
	Super::Deinitialize();
}

void UCreatureShipWorldBridge::HandleIncidentChanged(FShipIncident Incident)
{
	// Overlapping incidents: always re-evaluate against all active ones.
	Refresh();
}

void UCreatureShipWorldBridge::Refresh()
{
	UWorld* World = GetWorld();
	const UIncidentManager* IM = BoundIncidentManager.Get();
	UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	if (!World || !IM || !Director)
	{
		return;
	}

	TSet<const ACreatureTerritoryVolume*> DarkTerritories;
	for (TActorIterator<ACreatureTerritoryVolume> It(World); It; ++It)
	{
		const ACreatureTerritoryVolume* Territory = *It;
		if (Territory && Territory->ZoneTag.IsValid()
			&& IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Light, Territory->ZoneTag))
		{
			DarkTerritories.Add(Territory);
		}
	}

	Director->SetAggressionBoost(PowerCutBoostKey, FMath::Min(MaxBoost, AggressionPerDarkTerritory * DarkTerritories.Num()));

	// Creatures of a dark territory wake up (Creature.State.Awakened) while it stays dark.
	for (UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		const ACreatureTerritoryVolume* Territory = Brain ? Brain->GetTerritory() : nullptr;
		if (!Territory)
		{
			continue;
		}
		if (DarkTerritories.Contains(Territory))
		{
			Brain->AddStateTag(CreatureAITags::State_Awakened);
		}
		else
		{
			Brain->RemoveStateTag(CreatureAITags::State_Awakened);
		}
	}
}
