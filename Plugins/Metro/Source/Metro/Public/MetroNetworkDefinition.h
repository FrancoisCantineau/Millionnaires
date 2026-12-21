#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetroTypes.h"
#include "MetroNetworkDefinition.generated.h"

/**
 * A whole metro network as data: stations, lines, the tracks between stations, trains.
 * Set it in Project Settings > Game > Metro (Network). Placed actors name their entry by id.
 */
UCLASS(BlueprintType)
class METRO_API UMetroNetworkDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network", meta = (TitleProperty = "Id"))
	TArray<FMetroStationDef> Stations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network", meta = (TitleProperty = "Id"))
	TArray<FMetroLineDef> Lines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network", meta = (TitleProperty = "Id"))
	TArray<FMetroSegmentDef> Segments;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network", meta = (TitleProperty = "Id"))
	TArray<FMetroTrainDef> Trains;

	const FMetroStationDef* FindStation(FName Id) const { return Stations.FindByPredicate([Id](const FMetroStationDef& S) { return S.Id == Id; }); }
	const FMetroLineDef* FindLine(FName Id) const { return Lines.FindByPredicate([Id](const FMetroLineDef& L) { return L.Id == Id; }); }
	const FMetroSegmentDef* FindSegment(FName Id) const { return Segments.FindByPredicate([Id](const FMetroSegmentDef& S) { return S.Id == Id; }); }
	const FMetroTrainDef* FindTrain(FName Id) const { return Trains.FindByPredicate([Id](const FMetroTrainDef& T) { return T.Id == Id; }); }

	/** The segment of Line between A and B (either way), null if none. Line None = any line. */
	const FMetroSegmentDef* FindSegmentBetween(FName Line, FName A, FName B) const
	{
		return Segments.FindByPredicate([&](const FMetroSegmentDef& S)
		{
			return (Line.IsNone() || S.Line == Line)
				&& ((S.StationA == A && S.StationB == B) || (S.StationA == B && S.StationB == A));
		});
	}

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
