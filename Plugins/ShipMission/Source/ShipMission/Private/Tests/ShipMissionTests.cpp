#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Pawn.h"
#include "MissionAreaVolume.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "NativeGameplayTags.h"
#include "ShipMissionTags.h"
#include "Event/GameplayEventBus.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMission_Home, "GameCheck.ShipMission.Home");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMission_First, "GameCheck.ShipMission.First");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMission_Second, "GameCheck.ShipMission.Second");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMission_Event, "GameCheck.ShipMission.Event");

namespace ShipMissionTests
{
	/** Leave home, do First, come back. */
	static UMissionDefinition* MakeMission(FGameTestObjects& Objects)
	{
		UMissionDefinition* Mission = Objects.Make<UMissionDefinition>();
		Mission->StartAreaTag = TAG_GameCheckMission_Home;
		Mission->ReturnAreaTag = TAG_GameCheckMission_Home;
		Mission->ObjectiveTags.AddTag(TAG_GameCheckMission_First);
		Mission->Reward.Money = 150;
		return Mission;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipMissionLoop, "GameCheck.ShipMission.Loop", GameTest::Flags)
bool FGameCheckShipMissionLoop::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionRunSubsystem* Missions = Test.Begin(*this) ? Test.World<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return false;
	}
	UMissionDefinition* Mission = ShipMissionTests::MakeMission(Objects);
	const FGameTestEvent Reward(Test, TAG_Event_Mission_Reward);
	const FGameTestEvent Succeeded(Test, TAG_Event_Mission_Succeeded);

	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMission_Home);
	TestTrue(TEXT("The mission waits on the dashboard"), Missions->OfferMission(Mission) && Missions->IsMissionOffered(Mission));
	TestTrue(TEXT("It is taken"), Missions->TakeMission(Mission));
	TestTrue(TEXT("Ready, still at home"), Missions->GetState() == EMissionRunState::Ready && !Missions->IsMissionOffered(Mission));

	Missions->NotifyPlayerLeftArea(TAG_GameCheckMission_Home);
	TestTrue(TEXT("Outbound once out"), Missions->GetState() == EMissionRunState::Outbound);
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMission_Home);
	TestTrue(TEXT("Back too early: not done"), Missions->GetState() == EMissionRunState::Outbound);
	Missions->NotifyPlayerLeftArea(TAG_GameCheckMission_Home);

	Missions->CompleteObjective(TAG_GameCheckMission_First);
	TestTrue(TEXT("On the way back"), Missions->GetState() == EMissionRunState::Returning);
	TestEqual(TEXT("No reward before the return"), Reward.Num(), 0);
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMission_Home);
	TestTrue(TEXT("Succeeded at home"), Missions->GetState() == EMissionRunState::Succeeded);
	TestEqual(TEXT("Announced once"), Succeeded.Num(), 1);
	TestTrue(TEXT("Paid once, the right amount"), Reward.Num() == 1 && Reward.LastMagnitude() == 150.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipMissionObjectives, "GameCheck.ShipMission.Objectives", GameTest::Flags)
bool FGameCheckShipMissionObjectives::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionRunSubsystem* Missions = Test.Begin(*this) ? Test.World<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return false;
	}
	// First, then three times the event.
	UMissionDefinition* Mission = ShipMissionTests::MakeMission(Objects);
	FMissionEventObjective& Counted = Mission->EventObjectives.AddDefaulted_GetRef();
	Counted.ObjectiveTag = TAG_GameCheckMission_Second;
	Counted.EventTag = TAG_GameCheckMission_Event;
	Counted.Count = 3;
	Mission->Steps.AddDefaulted_GetRef().Objectives.AddTag(TAG_GameCheckMission_First);
	Mission->Steps.AddDefaulted_GetRef().Objectives.AddTag(TAG_GameCheckMission_Second);

	Missions->StartMission(Mission);
	TestTrue(TEXT("The first step is open"), Missions->IsObjectivePending(TAG_GameCheckMission_First));
	TestFalse(TEXT("The second one is not"), Missions->IsObjectivePending(TAG_GameCheckMission_Second));
	Missions->CompleteObjective(TAG_GameCheckMission_Second);
	TestFalse(TEXT("It cannot be done early"), Missions->IsObjectiveCompleted(TAG_GameCheckMission_Second));

	Missions->CompleteObjective(TAG_GameCheckMission_First);
	TestTrue(TEXT("The second step opens"), Missions->IsObjectivePending(TAG_GameCheckMission_Second));

	UGameplayEventBus* Bus = Test.Game<UGameplayEventBus>();
	for (int32 Time = 0; Time < 2; ++Time)
	{
		Bus->PublishEventWithDetails(TAG_GameCheckMission_Event, nullptr, FGameplayTagContainer());
	}
	int32 Current = 0;
	int32 Target = 0;
	TestTrue(TEXT("Two out of three"), Missions->GetObjectiveProgress(TAG_GameCheckMission_Second, Current, Target) && Current == 2 && Target == 3);
	TestFalse(TEXT("Not enough"), Missions->IsObjectiveCompleted(TAG_GameCheckMission_Second));
	Bus->PublishEventWithDetails(TAG_GameCheckMission_Event, nullptr, FGameplayTagContainer());
	TestTrue(TEXT("Three: done, only the return is left"), Missions->GetState() == EMissionRunState::Returning);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipMissionTime, "GameCheck.ShipMission.Time", GameTest::Flags)
bool FGameCheckShipMissionTime::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionRunSubsystem* Missions = Test.Begin(*this) ? Test.World<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return false;
	}
	UMissionDefinition* Mission = ShipMissionTests::MakeMission(Objects);
	for (const float Seconds : { 600.f, 1200.f })
	{
		FMissionCue& Cue = Mission->Cues.AddDefaulted_GetRef();
		Cue.Trigger = EMissionCueTrigger::AtElapsed;
		Cue.ElapsedSeconds = Seconds;
		Cue.bRaisesPressure = true;
	}
	UMissionDefinition* Other = ShipMissionTests::MakeMission(Objects);
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMission_Home);

	Missions->OfferMission(Mission);
	Missions->AdvanceClock(700.f);
	Missions->TakeMission(Mission);
	TestTrue(TEXT("The time lost on the dashboard counts"), Missions->GetElapsedTime() >= 700.f);
	TestEqual(TEXT("It already got worse once"), Missions->GetPressureLevel(), 1);
	Missions->AdvanceClock(600.f);
	TestEqual(TEXT("Then again"), Missions->GetPressureLevel(), 2);

	Missions->OfferMission(Other);
	TestTrue(TEXT("Another one can be taken while still at home"), Missions->TakeMission(Other) && Missions->GetActiveMission() == Other);
	TestTrue(TEXT("The first one goes back to the dashboard"), Missions->IsMissionOffered(Mission));
	Missions->NotifyPlayerLeftArea(TAG_GameCheckMission_Home);
	TestFalse(TEXT("No other once gone"), Missions->TakeMission(Mission));

	const FGameTestEvent Failed(Test, TAG_Event_Mission_Failed);
	const FGameTestEvent Lost(Test, TAG_Event_Mission_Lost);
	const FGameTestEvent Reward(Test, TAG_Event_Mission_Reward);
	Missions->LoseMission(Mission);
	TestTrue(TEXT("Lost without going: the running one goes on"), Lost.Num() == 1 && Failed.Num() == 0 && Missions->IsMissionRunning());
	Missions->FailMission();
	TestTrue(TEXT("Failed"), Failed.Num() == 1 && Missions->GetState() == EMissionRunState::Failed);
	TestEqual(TEXT("Nothing is paid for a failure"), Reward.Num(), 0);
	return true;
}

/** The volumes a level designer places: a real pawn walks in and out of a real box. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipMissionArea, "GameCheck.ShipMission.Area", GameTest::Flags)
bool FGameCheckShipMissionArea::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionRunSubsystem* Missions = Test.Begin(*this) ? Test.World<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return false;
	}
	const AMissionAreaVolume* Home = Test.Spawn<AMissionAreaVolume>(FVector::ZeroVector, [](AMissionAreaVolume& Area) { Area.AreaTag = TAG_GameCheckMission_Home; });
	APawn* Player = Test.AddPlayer(FVector::ZeroVector);
	Test.Tick(1.5f);
	if (!TestTrue(TEXT("The player is seen inside"), Home && Player && Home->IsPlayerInside()))
	{
		return true;
	}
	UMissionDefinition* Mission = ShipMissionTests::MakeMission(Objects);
	Missions->StartMission(Mission);
	TestTrue(TEXT("Ready at home"), Missions->GetState() == EMissionRunState::Ready);

	Player->SetActorLocation(FVector(5000.f, 0.f, 0.f));
	Test.Tick(1.f);
	TestTrue(TEXT("Outbound once out of the box"), !Home->IsPlayerInside() && Missions->GetState() == EMissionRunState::Outbound);
	Missions->CompleteObjective(TAG_GameCheckMission_First);
	Player->SetActorLocation(FVector::ZeroVector);
	Test.Tick(1.f);
	TestTrue(TEXT("Succeeded back in the box"), Missions->GetState() == EMissionRunState::Succeeded);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
