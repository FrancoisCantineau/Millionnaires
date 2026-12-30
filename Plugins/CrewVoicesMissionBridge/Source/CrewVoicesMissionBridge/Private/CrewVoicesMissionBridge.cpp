#include "CrewVoicesMissionBridge.h"

#include "CrewVoicesSubsystem.h"
#include "Engine/World.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "Modules/ModuleManager.h"
#include "TimerManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CrewVoicesMissionBridge)

namespace CrewVoicesMissionPrivate
{
	/** Same situation names as the triggers of the book. None = no other words for these cues. */
	FName SituationOf(const FMissionCue& Cue)
	{
		switch (Cue.Trigger)
		{
		case EMissionCueTrigger::OnLeftStartArea: return TEXT("Mission.Departure");
		case EMissionCueTrigger::OnObjectiveCompleted: return TEXT("Mission.Objective");
		case EMissionCueTrigger::OnReturning: return TEXT("Mission.Returning");
		case EMissionCueTrigger::OnSucceeded: return TEXT("Mission.Succeeded");
		case EMissionCueTrigger::OnFailed: return TEXT("Mission.Failed");
		case EMissionCueTrigger::AtElapsed: return TEXT("Mission.Pressure");
		default: return NAME_None;
		}
	}
}

bool UCrewVoicesMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewVoicesMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>();
	UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(&InWorld);
	if (!Missions || !Voices)
	{
		return;
	}
	EditHandle = Missions->OnEditCue.AddUObject(this, &UCrewVoicesMissionBridge::EditCue);
	Voices->SetPlayerPlace(ECrewVoicePlace::Unknown);
	Voices->SetTopic(FGameplayTagContainer());
	InWorld.GetTimerManager().SetTimer(UpdateTimer, FTimerDelegate::CreateUObject(this, &UCrewVoicesMissionBridge::UpdatePlayer), 1.f, true);
}

void UCrewVoicesMissionBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimer);
		if (UMissionRunSubsystem* Missions = World->GetSubsystem<UMissionRunSubsystem>())
		{
			Missions->OnEditCue.Remove(EditHandle);
		}
	}
	Super::Deinitialize();
}

void UCrewVoicesMissionBridge::UpdatePlayer()
{
	const UWorld* World = GetWorld();
	const UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(World);
	if (!Missions || !Voices)
	{
		return;
	}
	const bool bHome = Missions->IsPlayerHome();
	const EMissionRunState State = Missions->GetState();
	bHomeSeen |= bHome || State == EMissionRunState::Outbound || State == EMissionRunState::Returning;
	// A level without a control room volume: nobody knows where home is.
	Voices->SetPlayerPlace(!bHomeSeen ? ECrewVoicePlace::Unknown : (bHome ? ECrewVoicePlace::Home : ECrewVoicePlace::Away));

	FGameplayTagContainer Topic;
	const UMissionDefinition* Mission = Missions->GetActiveMission();
	if (Mission && Missions->IsMissionRunning() && Mission->MissionTag.IsValid())
	{
		Topic.AddTag(Mission->MissionTag);
	}
	Voices->SetTopic(Topic);
}

void UCrewVoicesMissionBridge::EditCue(const UMissionDefinition* Mission, FMissionCue& Cue)
{
	UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(GetWorld());
	if (!Mission || !Voices || Cue.Subtitle.IsEmpty() || !Voices->IsCrewCharacter(Cue.SpeakerId))
	{
		return; // the ship's computer always says its own lines
	}

	FName Situation = CrewVoicesMissionPrivate::SituationOf(Cue);
	const UMissionRunSubsystem* Missions = GetWorld()->GetSubsystem<UMissionRunSubsystem>();
	const bool bOutForIt = Missions && Missions->GetActiveMission() == Mission
		&& (Missions->GetState() == EMissionRunState::Outbound || Missions->GetState() == EMissionRunState::Returning);
	if (Cue.Trigger == EMissionCueTrigger::OnFailed && !bOutForIt)
	{
		Situation = NAME_None; // lost while nobody went: the other words comfort someone who tried
	}
	// The departure is counted when the player leaves, before its cue.
	const bool bPlayedBefore = Voices->GetTimes(TEXT("Mission.Departure"), Mission->MissionTag) > 1;
	if (!Situation.IsNone() && (bPlayedBefore || !Voices->IsListenerStarter()))
	{
		FCrewVoiceRequest Request;
		Request.Situation = Situation;
		Request.Priority = 60;
		if (Mission->MissionTag.IsValid())
		{
			Request.About.AddTag(Mission->MissionTag);
		}
		if (Cue.ObjectiveTag.IsValid())
		{
			Request.About.AddTag(Cue.ObjectiveTag);
		}
		if (Voices->React(Request))
		{
			Cue.Subtitle = FText::GetEmpty();
			Cue.Voice = nullptr;
			return;
		}
	}

	if (!Voices->CanTalkFromHome(Cue.SpeakerId))
	{
		const FName StandIn = Voices->FindStandIn();
		if (!StandIn.IsNone())
		{
			Cue.SpeakerId = StandIn;
			Cue.Voice = nullptr; // recorded by somebody else
		}
	}
}
