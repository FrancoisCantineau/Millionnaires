// MetroLineComponent.cpp
#include "MetroLineComponent.h"
#include "ShipWorldTags.h"
#include "Map/Events/IncidentManager.h"
#include "Engine/GameInstance.h"
#include "SplineFollowerComponent.h"
#include "MetroStation.h"
#include "Kismet/GameplayStatics.h"

UMetroLineComponent::UMetroLineComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetroLineComponent::BeginPlay()
{
	Super::BeginPlay();
	SubscribeToIncidentManager();
}

void UMetroLineComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	UnsubscribeFromIncidentManager();
}

void UMetroLineComponent::RegisterTrain(USplineFollowerComponent* Train)
{
	RegisteredTrains.AddUnique(Train);
}

void UMetroLineComponent::UnregisterTrain(USplineFollowerComponent* Train)
{
	RegisteredTrains.Remove(Train);
}

TArray<FMetroArrivalInfo> UMetroLineComponent::GetNextArrivals(AMetroStation* Station, int32 MaxCount) const
{
	TArray<FMetroArrivalInfo> Results;
	if (!Station)
	{
		return Results;
	}

	for (USplineFollowerComponent* Train : RegisteredTrains)
	{
		if (!Train)
		{
			continue;
		}

		const float ETA = Train->GetEstimatedTimeToStation(Station);
		if (ETA >= 0.f)
		{
			FMetroArrivalInfo Info;
			Info.Train = Train;
			Info.EstimatedSeconds = ETA;
			Results.Add(Info);
		}
	}

	Results.Sort([](const FMetroArrivalInfo& A, const FMetroArrivalInfo& B)
	{
		return A.EstimatedSeconds < B.EstimatedSeconds;
	});

	if (Results.Num() > MaxCount)
	{
		Results.SetNum(MaxCount);
	}

	return Results;
}

void UMetroLineComponent::SubscribeToIncidentManager()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	if (!IsValid(GI))
	{
		return;
	}

	UIncidentManager* IM = GI->GetSubsystem<UIncidentManager>();
	if (!IsValid(IM))
	{
		return;
	}

	IM->OnIncidentTriggered.AddDynamic(this, &UMetroLineComponent::OnIncidentTriggeredDelegate);
	IM->OnIncidentResolved.AddDynamic(this, &UMetroLineComponent::OnIncidentResolvedDelegate);
}

void UMetroLineComponent::UnsubscribeFromIncidentManager()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	if (!IsValid(GI))
	{
		return;
	}

	UIncidentManager* IM = GI->GetSubsystem<UIncidentManager>();
	if (!IsValid(IM))
	{
		return;
	}

	IM->OnIncidentTriggered.RemoveDynamic(this, &UMetroLineComponent::OnIncidentTriggeredDelegate);
	IM->OnIncidentResolved.RemoveDynamic(this, &UMetroLineComponent::OnIncidentResolvedDelegate);
}

void UMetroLineComponent::OnIncidentTriggeredDelegate(FShipIncident Incident)
{
	// Hierarchical zones: a cut on Zone.Quarter reaches Zone.Quarter.Deck2.
	if (!UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Transit, ZoneType))
	{
		return;
	}

	for (USplineFollowerComponent* Train : RegisteredTrains)
	{
		if (Train)
		{
			Train->SetHeldByIncident(true);
		}
	}
}

void UMetroLineComponent::OnIncidentResolvedDelegate(FShipIncident Incident)
{
	// Hierarchical zones: a cut on Zone.Quarter reaches Zone.Quarter.Deck2.
	if (!UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Transit, ZoneType))
	{
		return;
	}

	// Overlapping incidents (deck + whole zone): wait for the last one.
	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this);
	const UIncidentManager* IM = GameInstance ? GameInstance->GetSubsystem<UIncidentManager>() : nullptr;
	if (IM && IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Transit, ZoneType))
	{
		return;
	}

	for (USplineFollowerComponent* Train : RegisteredTrains)
	{
		if (Train)
		{
			Train->SetHeldByIncident(false);
		}
	}
}