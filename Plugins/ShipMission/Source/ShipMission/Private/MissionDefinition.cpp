#include "MissionDefinition.h"

FText UMissionDefinition::GetObjectiveText(FGameplayTag ObjectiveTag) const
{
	for (const FMissionEventObjective& Objective : EventObjectives)
	{
		if (Objective.ObjectiveTag == ObjectiveTag && !Objective.Description.IsEmpty())
		{
			return Objective.Description;
		}
	}
	for (const FMissionObjectiveText& Text : ObjectiveTexts)
	{
		if (Text.ObjectiveTag == ObjectiveTag && !Text.Description.IsEmpty())
		{
			return Text.Description;
		}
	}
	FString Name = ObjectiveTag.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}
