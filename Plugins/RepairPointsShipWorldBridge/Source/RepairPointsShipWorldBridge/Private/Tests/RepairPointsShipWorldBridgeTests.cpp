#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Map/Events/IncidentManager.h"
#include "NativeGameplayTags.h"
#include "RepairPoint.h"
#include "RepairPointComponent.h"
#include "ShipWorldTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckRepairShip_Zone, "GameCheck.RepairPointsShipWorld.Zone");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckRepairShip_Other, "GameCheck.RepairPointsShipWorld.Other");

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckRepairPointsShipWorldPower, "GameCheck.RepairPointsShipWorld.Power", GameTest::Flags)
bool FGameCheckRepairPointsShipWorldPower::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	UIncidentManager* Incidents = Test.Begin(*this) ? Test.Game<UIncidentManager>() : nullptr;
	if (!Incidents)
	{
		return false;
	}
	const ARepairPoint* Cabinet = Test.Spawn<ARepairPoint>(FVector::ZeroVector, [](ARepairPoint& Actor)
	{
		Actor.Repair->ProblemTag = ShipWorldTags::Incident_Power;
		Actor.Repair->Zone = TAG_GameCheckRepairShip_Zone;
	});
	if (!Cabinet)
	{
		return false;
	}
	Incidents->CutPower(TAG_GameCheckRepairShip_Other);
	TestFalse(TEXT("A cut elsewhere is not its business"), Cabinet->Repair->IsBroken());
	Incidents->CutPower(TAG_GameCheckRepairShip_Zone);
	TestTrue(TEXT("Broken by the cut in its zone"), Cabinet->Repair->IsBroken());

	Cabinet->Repair->FinishRepair(nullptr);
	TestFalse(TEXT("Mending it brings the current back"), Incidents->IsPowerCut(TAG_GameCheckRepairShip_Zone));
	TestTrue(TEXT("In its zone only"), Incidents->IsPowerCut(TAG_GameCheckRepairShip_Other));

	Incidents->CutPower(TAG_GameCheckRepairShip_Zone);
	Incidents->RestorePower(TAG_GameCheckRepairShip_Zone);
	TestFalse(TEXT("Nothing left to mend once somebody else did it"), Cabinet->Repair->IsBroken());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
