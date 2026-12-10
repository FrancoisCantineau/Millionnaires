#include "Dispatch/Missions/DispatchMissionDefinition.h"

#include "Dispatch/Missions/DispatchMissionEvent.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"

#define LOCTEXT_NAMESPACE "DispatchMissionDefinition"

EDataValidationResult UDispatchMissionDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (successModel.minAgents > successModel.maxAgents)
	{
		Context.AddError(LOCTEXT("Agents", "Min Agents is above Max Agents."));
		Result = EDataValidationResult::Invalid;
	}

	TSet<FName> Ids;
	for (int32 i = 0; i < events.Num(); ++i)
	{
		const UDispatchMissionEvent* Event = events[i];
		if (!Event)
		{
			Context.AddWarning(FText::Format(LOCTEXT("NullEvent", "Event {0} is empty."), FText::AsNumber(i)));
			continue;
		}
		if (!Event->EventId.IsNone())
		{
			if (Ids.Contains(Event->EventId))
			{
				Context.AddError(FText::Format(LOCTEXT("DupEvent", "Event id {0} is used twice."), FText::FromName(Event->EventId)));
				Result = EDataValidationResult::Invalid;
			}
			Ids.Add(Event->EventId);
		}
		if (Event->Stages == 0)
		{
			Context.AddWarning(FText::Format(LOCTEXT("NoStage", "Event {0} has no stage: it never happens."), FText::AsNumber(i)));
		}
	}

	for (const FDispatchRewardEntry& Reward : rewards)
	{
		if (!Reward.Resource.IsValid() && Reward.Item.IsNull())
		{
			Context.AddWarning(LOCTEXT("EmptyReward", "A reward has neither a resource nor an item."));
		}
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
#endif
