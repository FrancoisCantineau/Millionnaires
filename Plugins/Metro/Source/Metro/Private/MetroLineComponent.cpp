// MetroLineComponent.cpp
#include "MetroLineComponent.h"
#include "SplineFollowerComponent.h"
#include "MetroStation.h"

FOnMetroLineLifecycle UMetroLineComponent::OnLineBeginPlay;
FOnMetroLineLifecycle UMetroLineComponent::OnLineEndPlay;

UMetroLineComponent::UMetroLineComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetroLineComponent::BeginPlay()
{
	Super::BeginPlay();
	OnLineBeginPlay.Broadcast(this);
}

void UMetroLineComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnLineEndPlay.Broadcast(this);
	Super::EndPlay(EndPlayReason);
}

void UMetroLineComponent::RegisterTrain(USplineFollowerComponent* Train)
{
	if (!Train)
	{
		return;
	}
	RegisteredTrains.AddUnique(Train);
	if (bLineHeld)
	{
		Train->SetHeldByIncident(true);
	}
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

void UMetroLineComponent::SetLineHeld(bool bHeld)
{
	if (bHeld)
	{
		HoldLine(TEXT("Default"));
	}
	else
	{
		ReleaseLine(TEXT("Default"));
	}
}

void UMetroLineComponent::HoldLine(FName Reason)
{
	HoldReasons.Add(Reason);
	UpdateHeld();
}

void UMetroLineComponent::ReleaseLine(FName Reason)
{
	HoldReasons.Remove(Reason);
	UpdateHeld();
}

void UMetroLineComponent::UpdateHeld()
{
	const bool bHeld = HoldReasons.Num() > 0;
	if (bLineHeld == bHeld)
	{
		return;
	}
	bLineHeld = bHeld;

	for (USplineFollowerComponent* Train : RegisteredTrains)
	{
		if (Train)
		{
			Train->SetHeldByIncident(bHeld);
		}
	}
	OnLineHeldChanged.Broadcast(this, bHeld);
}

TArray<USplineFollowerComponent*> UMetroLineComponent::GetTrains() const
{
	TArray<USplineFollowerComponent*> Result;
	for (USplineFollowerComponent* Train : RegisteredTrains)
	{
		if (Train)
		{
			Result.Add(Train);
		}
	}
	return Result;
}
