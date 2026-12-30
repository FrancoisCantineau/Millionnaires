#include "PlayerHUDMissionBridge.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDMissionBridge"

void UPlayerHUDMissionBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const UWorld* World = Pawn.GetWorld();
	const UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	const UMissionDefinition* Mission = Missions && Missions->IsMissionRunning() ? Missions->GetActiveMission() : nullptr;
	if (!Mission)
	{
		return;
	}

	FHUDObjective Shown;
	Shown.Title = Mission->Title;
	if (Missions->GetState() == EMissionRunState::Returning)
	{
		// The steps are behind: what stayed with someone who fell, then the way back.
		FMissionReturnHold Hold;
		if (Missions->GetReturnHold(Hold))
		{
			FHUDObjectiveLine Fetch;
			Fetch.Text = Hold.Text;
			Shown.Lines.Add(Fetch);
		}
		FHUDObjectiveLine Back;
		Back.Text = GameText::Get(TEXT("HUD.Mission.Return"), LOCTEXT("Return", "Go back to the control room"));
		Shown.Lines.Add(Back);
	}
	else
	{
		for (const FGameplayTag& Objective : Mission->GetRequiredObjectives())
		{
			FHUDObjectiveLine Line;
			Line.bDone = Missions->IsObjectiveCompleted(Objective);
			if (!Line.bDone && !Missions->IsObjectivePending(Objective))
			{
				continue; // a later step: not yet
			}
			Line.Text = Mission->GetObjectiveText(Objective);
			int32 Current = 0;
			int32 Target = 0;
			if (!Line.bDone && Missions->GetObjectiveProgress(Objective, Current, Target) && Target > 1)
			{
				Line.Text = FText::Format(GameText::Get(TEXT("HUD.Mission.Count"), LOCTEXT("Count", "{0} ({1}/{2})")), Line.Text, FText::AsNumber(Current), FText::AsNumber(Target));
			}
			Shown.Lines.Add(Line);
		}
	}

	// What the other systems wrote on the dashboard: time left, who is on the way, parts to bring. Same join as there.
	for (const FMissionNote& Note : Missions->GetMissionNotes(Mission))
	{
		if (!Note.Status.IsEmpty())
		{
			Shown.Status = Shown.Status.IsEmpty() ? Note.Status : FText::Format(LOCTEXT("StatusJoin", "{0} - {1}"), Shown.Status, Note.Status);
		}
		if (Missions->GetState() != EMissionRunState::Returning)
		{
			Shown.Details.Append(Note.Lines);
		}
	}
	const int32 Pressure = Missions->GetPressureLevel();
	if (Shown.Status.IsEmpty() && Pressure > 0)
	{
		Shown.Status = GameText::Get(TEXT("HUD.Mission.Worse"), LOCTEXT("Worse", "It is getting worse"));
	}
	Shown.Alert = Pressure >= 3 ? EHUDAlert::Critical : (Pressure > 0 ? EHUDAlert::Low : EHUDAlert::Normal);
	HUD.SetObjective(Shown);
}

#undef LOCTEXT_NAMESPACE
