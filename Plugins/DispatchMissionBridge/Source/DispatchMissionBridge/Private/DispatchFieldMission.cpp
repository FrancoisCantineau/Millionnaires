#include "DispatchFieldMission.h"

#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "DispatchMissionBridge"

namespace DispatchMissionTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Field, "Mission.Field", "A Dispatch offer the player does in person.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Objective_Field_Reach, "Objective.Field.Reach", "Get to the zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Objective_Field_Bring, "Objective.Field.Bring", "Put the supplies in the control room stores.");
}

void UDispatchFieldMission::Build()
{
	const UDispatchMissionDefinition* SourceMission = Order.Source.LoadSynchronous();
	const FText Zone = Order.Target.ZoneName;

	MissionTag = DispatchMissionTags::Mission_Field;
	Title = SourceMission ? FText::Format(LOCTEXT("Title", "{0} - {1}"), SourceMission->title, Zone) : Zone;
	Briefing = SourceMission ? SourceMission->description : FText::GetEmpty();
	ObjectiveTags.Reset();
	ObjectiveTexts.Reset();

	FMissionObjectiveText& Reach = ObjectiveTexts.AddDefaulted_GetRef();
	Reach.ObjectiveTag = DispatchMissionTags::Objective_Field_Reach;
	Reach.Description = FText::Format(GameText::Get(TEXT("DispatchMission.Objective.Reach"), LOCTEXT("Reach", "Get to: {0}")), Zone);
	ObjectiveTags.AddTag(Reach.ObjectiveTag);

	if (Order.Wanted > 0.f)
	{
		const UDispatchRadioLines* Lines = GetDefault<UDispatchSettings>()->RadioLines.LoadSynchronous();
		if (!Lines)
		{
			Lines = GetDefault<UDispatchRadioLines>();
		}
		FMissionObjectiveText& Bring = ObjectiveTexts.AddDefaulted_GetRef();
		Bring.ObjectiveTag = DispatchMissionTags::Objective_Field_Bring;
		Bring.Description = FText::Format(GameText::Get(TEXT("DispatchMission.Objective.Bring"), LOCTEXT("Bring", "Put in the stores: {0} x {1}")),
			FText::AsNumber(FMath::CeilToInt(Order.Wanted)), Lines->GetResourceName(Order.Target.Resource));
		ObjectiveTags.AddTag(Bring.ObjectiveTag);
	}
}

#undef LOCTEXT_NAMESPACE
