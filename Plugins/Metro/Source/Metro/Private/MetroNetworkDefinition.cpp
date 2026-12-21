#include "MetroNetworkDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"

#define LOCTEXT_NAMESPACE "MetroNetworkDefinition"

EDataValidationResult UMetroNetworkDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	TSet<FName> StationIds;
	for (const FMetroStationDef& Station : Stations)
	{
		if (Station.Id.IsNone() || StationIds.Contains(Station.Id))
		{
			Context.AddError(FText::Format(LOCTEXT("BadStation", "Station id empty or used twice: {0}"), FText::FromName(Station.Id)));
			Result = EDataValidationResult::Invalid;
		}
		StationIds.Add(Station.Id);
	}

	TSet<FName> LineIds;
	for (const FMetroLineDef& Line : Lines)
	{
		LineIds.Add(Line.Id);
		for (const FName& Station : Line.Stations)
		{
			if (!StationIds.Contains(Station))
			{
				Context.AddError(FText::Format(LOCTEXT("LineStation", "Line {0} names an unknown station {1}"), FText::FromName(Line.Id), FText::FromName(Station)));
				Result = EDataValidationResult::Invalid;
			}
		}
	}

	for (const FMetroSegmentDef& Segment : Segments)
	{
		if (!StationIds.Contains(Segment.StationA) || !StationIds.Contains(Segment.StationB) || !LineIds.Contains(Segment.Line))
		{
			Context.AddError(FText::Format(LOCTEXT("Segment", "Segment {0} names an unknown line or station"), FText::FromName(Segment.Id)));
			Result = EDataValidationResult::Invalid;
		}
	}

	for (const FMetroTrainDef& Train : Trains)
	{
		if (!LineIds.Contains(Train.Line))
		{
			Context.AddError(FText::Format(LOCTEXT("Train", "Train {0} names an unknown line"), FText::FromName(Train.Id)));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
#endif
