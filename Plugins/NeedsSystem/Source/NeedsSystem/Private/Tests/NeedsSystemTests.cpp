#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HungerComponent.h"
#include "StructUtils/InstancedStruct.h"
#include "Time/GameClockSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckNeedsHunger, "GameCheck.Needs.Hunger", GameTest::Flags)
bool FGameCheckNeedsHunger::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	const UGameClockSubsystem* Clock = Test.Begin(*this) ? Test.Game<UGameClockSubsystem>() : nullptr;
	AActor* Body = Clock ? Test.Spawn<AActor>() : nullptr;
	if (!Body)
	{
		return false;
	}
	UHungerComponent* Hunger = FGameTestWorld::AddComponent<UHungerComponent>(*Body, [](UHungerComponent&) {});
	Test.Tick(1.f);
	TestTrue(TEXT("Fed at first"), Hunger->GetSatietyRatio() > 0.9f && !Hunger->IsStarving());
	const FInstancedStruct Saved = ISaveable::Execute_CaptureState(Hunger);
	const float Fed = Hunger->GetSatiety();

	const float PerHour = Hunger->GetCurrentDecayPerGameHour();
	TestTrue(TEXT("It gets hungry with time"), PerHour > 0.f);
	Test.PassTime(Clock->HoursToGameSeconds(10.f));
	Test.Tick(1.f);
	TestEqual(TEXT("Ten hours later"), Fed - Hunger->GetSatiety(), PerHour * 10.f, PerHour * 0.5f);

	Hunger->SetDecayModifier(TEXT("GameCheck"), 0.f);
	const float Held = Hunger->GetSatiety();
	Test.PassTime(Clock->HoursToGameSeconds(10.f));
	Test.Tick(1.f);
	TestEqual(TEXT("Nothing is lost while it is held"), Hunger->GetSatiety(), Held, 0.01f);
	Hunger->RemoveDecayModifier(TEXT("GameCheck"));

	Hunger->SetSatiety(0.f);
	TestTrue(TEXT("Empty: starving"), Hunger->IsStarving());
	Hunger->AddSatiety(50.f);
	TestFalse(TEXT("A meal ends it"), Hunger->IsStarving());
	ISaveable::Execute_RestoreState(Hunger, Saved);
	TestEqual(TEXT("The save brings it back"), Hunger->GetSatiety(), Fed, 0.01f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
