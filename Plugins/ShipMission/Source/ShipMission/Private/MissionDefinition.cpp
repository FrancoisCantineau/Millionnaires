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

bool UMissionDefinition::IsObjectiveOpen(const FGameplayTag& ObjectiveTag, const FGameplayTagContainer& Done) const
{
	const int32 Step = Steps.IndexOfByPredicate([&ObjectiveTag](const FMissionStep& Other) { return Other.Objectives.HasTagExact(ObjectiveTag); });
	if (Step == INDEX_NONE)
	{
		return true;
	}
	const FGameplayTagContainer Required = GetRequiredObjectives();
	for (int32 Index = 0; Index < Step; ++Index)
	{
		for (const FGameplayTag& Before : Steps[Index].Objectives)
		{
			// A step may name an objective the mission does not have: it must not lock the rest.
			if (Required.HasTagExact(Before) && !Done.HasTagExact(Before))
			{
				return false;
			}
		}
	}
	return true;
}
