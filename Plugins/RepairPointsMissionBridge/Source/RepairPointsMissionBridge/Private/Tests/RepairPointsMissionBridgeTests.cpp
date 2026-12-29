#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "MissionDefinition.h"
#include "MissionObjectiveComponent.h"
#include "MissionRunSubsystem.h"
#include "NativeGameplayTags.h"
#include "RepairPoint.h"
#include "RepairPointComponent.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckRepairMission_Relay, "GameCheck.RepairPointsMission.Relay");

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckRepairPointsMissionObjective, "GameCheck.RepairPointsMission.Objective", GameTest::Flags)
bool FGameCheckRepairPointsMissionObjective::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionRunSubsystem* Missions = Test.Begin(*this) ? Test.World<UMissionRunSubsystem>() : nullptr;
	if (!Missions)
	{
		return false;
	}
	const ARepairPoint* Point = Test.Spawn<ARepairPoint>(FVector::ZeroVector, [](ARepairPoint& Actor)
	{
		Actor.Repair->RepairTag = TAG_GameCheckRepairMission_Relay;
		FGameTestWorld::AddComponent<UMissionObjectiveComponent>(Actor, [](UMissionObjectiveComponent& Objective) { Objective.ObjectiveTag = TAG_GameCheckRepairMission_Relay; });
	});
	if (!Point)
	{
		return false;
	}
	UMissionDefinition* Mission = Objects.Make<UMissionDefinition>();
	Mission->ObjectiveTags.AddTag(TAG_GameCheckRepairMission_Relay);

	TestTrue(TEXT("The level can hold this mission"), Missions->AreObjectivesPlaced(Mission));
	TestFalse(TEXT("Nothing to mend without a mission"), Point->Repair->IsBroken());
	Missions->StartMission(Mission);
	TestTrue(TEXT("The mission breaks it"), Point->Repair->IsBroken());
	Point->Repair->FinishRepair(nullptr);
	TestFalse(TEXT("Mended"), Point->Repair->IsBroken());
	TestTrue(TEXT("The objective is done"), Missions->IsObjectiveCompleted(TAG_GameCheckRepairMission_Relay));

	Missions->AbortMission();
	Missions->StartMission(Mission);
	TestTrue(TEXT("Broken again for a new mission"), Point->Repair->IsBroken());
	Missions->AbortMission();
	TestFalse(TEXT("Not asked for once it is dropped"), Point->Repair->IsBroken());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
