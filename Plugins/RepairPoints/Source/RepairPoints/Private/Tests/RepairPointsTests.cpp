#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Pawn.h"
#include "NativeGameplayTags.h"
#include "RepairPoint.h"
#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "RepairPointsTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckRepair_Pair, "GameCheck.RepairPoints.Pair");

namespace RepairPointsTests
{
	/** Broken, and mended in four seconds of work by anybody. */
	static ARepairPoint* SpawnBroken(FGameTestWorld& Test, const FVector& Location, float HoldSeconds = 0.f)
	{
		return Test.Spawn<ARepairPoint>(Location, [HoldSeconds](ARepairPoint& Point)
		{
			Point.Repair->bStartsBroken = true;
			Point.Repair->RepairSeconds = 4.f;
			if (HoldSeconds > 0.f)
			{
				Point.Repair->HoldGroup = TAG_GameCheckRepair_Pair;
				Point.Repair->HoldSeconds = HoldSeconds;
			}
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckRepairPointsWork, "GameCheck.RepairPoints.Work", GameTest::Flags)
bool FGameCheckRepairPointsWork::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	URepairPointsSubsystem* Points = Test.Begin(*this) ? Test.World<URepairPointsSubsystem>() : nullptr;
	if (!Points)
	{
		return false;
	}
	Points->WorkSpeed.Unbind(); // a talent of the crew must not change the four seconds
	APawn* Player = Test.AddPlayer();
	const ARepairPoint* Actor = RepairPointsTests::SpawnBroken(Test, FVector(100.f, 0.f, 0.f));
	if (!Actor || !Player)
	{
		AddError(TEXT("The repair point or the player could not be spawned."));
		return false;
	}
	URepairPointComponent* Repair = Actor->Repair;
	const FGameTestEvent Done(Test, RepairPointsTags::Event_Repair_Done);
	TestTrue(TEXT("Broken at first"), Repair->IsBroken() && !Repair->IsRepairing());

	TestTrue(TEXT("The work starts"), Repair->StartRepair(Player));
	Test.Tick(2.f);
	TestEqual(TEXT("Half way"), Repair->GetProgress01(), 0.5f, 0.1f);

	Player->SetActorLocation(FVector(3000.f, 0.f, 0.f));
	Test.Tick(1.f);
	TestFalse(TEXT("Too far: the work stops"), Repair->IsRepairing());
	TestEqual(TEXT("What was done stays"), Repair->GetProgress01(), 0.5f, 0.1f);

	Player->SetActorLocation(FVector::ZeroVector);
	Repair->StartRepair(Player);
	Test.Tick(2.5f);
	TestFalse(TEXT("Mended"), Repair->IsBroken());
	TestEqual(TEXT("Announced once"), Done.Num(), 1);
	TestFalse(TEXT("Nothing left to do on it"), Repair->StartRepair(Player));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckRepairPointsPair, "GameCheck.RepairPoints.Pair", GameTest::Flags)
bool FGameCheckRepairPointsPair::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	const ARepairPoint* First = RepairPointsTests::SpawnBroken(Test, FVector::ZeroVector, 10.f);
	const ARepairPoint* Second = RepairPointsTests::SpawnBroken(Test, FVector(1000.f, 0.f, 0.f), 10.f);
	if (!First || !Second)
	{
		return false;
	}
	First->Repair->FinishRepair(nullptr);
	TestTrue(TEXT("The first one holds, for now"), First->Repair->IsHeld() && First->Repair->IsBroken());
	Test.Tick(11.f, 0.1f);
	TestTrue(TEXT("Too slow: it slips"), !First->Repair->IsHeld() && First->Repair->IsBroken());

	First->Repair->FinishRepair(nullptr);
	Test.Tick(5.f, 0.1f);
	Second->Repair->FinishRepair(nullptr);
	TestTrue(TEXT("Both in time: both mended"), !First->Repair->IsBroken() && !Second->Repair->IsBroken());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
