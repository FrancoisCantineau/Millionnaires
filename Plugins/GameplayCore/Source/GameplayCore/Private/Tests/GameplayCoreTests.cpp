#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/GameplayEventContext.h"
#include "Engine/DeveloperSettings.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/PackageName.h"
#include "NativeGameplayTags.h"
#include "Time/GameClockSubsystem.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckCore_Parent, "GameCheck.Core.Parent");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckCore_Child, "GameCheck.Core.Parent.Child");

/** The test world itself: if this one fails, look here before the others. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckCoreWorld, "GameCheck.Core.World", GameTest::Flags)
bool FGameCheckCoreWorld::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	TestTrue(TEXT("The world knows its game instance"), Test.GetWorld()->GetGameInstance() == Test.GetGameInstance());
	TestTrue(TEXT("The game instance knows its world"), Test.GetGameInstance()->GetWorld() == Test.GetWorld());
	TestTrue(TEXT("The systems of the game are there"), Test.Game<UGameplayEventBus>() && Test.Game<UGameClockSubsystem>());

	int32 Fired = 0;
	FTimerHandle Timer;
	Test.GetWorld()->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateLambda([&Fired]() { ++Fired; }), 1.f, true);
	const double Before = Test.GetWorld()->GetTimeSeconds();
	Test.Tick(3.5f);
	Test.GetWorld()->GetTimerManager().ClearTimer(Timer);
	TestEqual(TEXT("Time of the world"), static_cast<float>(Test.GetWorld()->GetTimeSeconds() - Before), 3.5f, 0.1f);
	TestEqual(TEXT("A timer of 1 s fires 3 times in 3.5 s"), Fired, 3);

	const APawn* Player = Test.AddPlayer(FVector(100.f, 0.f, 0.f));
	Test.Tick(1.f);
	TestTrue(TEXT("A player controls its pawn"), Player && Test.GetPlayer() && Test.GetPlayer()->GetPawn() == Player);
	TestTrue(TEXT("The pawn stays where it was put"), Player && Player->GetActorLocation().Equals(FVector(100.f, 0.f, 0.f), 1.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckCoreClock, "GameCheck.Core.Clock", GameTest::Flags)
bool FGameCheckCoreClock::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	UGameClockSubsystem* Clock = Test.Begin(*this) ? Test.Game<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return false;
	}
	FString Order;
	double FiredAt = 0.0;
	const double Start = Clock->GetGameTimeSeconds();
	Clock->ScheduleNativeIn(200.0, Clock, [&Order]() { Order += TEXT("B"); });
	Clock->ScheduleNativeIn(100.0, Clock, [&Order, &FiredAt, Clock]() { Order += TEXT("A"); FiredAt = Clock->GetGameTimeSeconds(); });
	const int32 Cancelled = Clock->ScheduleNativeIn(150.0, Clock, [&Order]() { Order += TEXT("X"); });
	Clock->ScheduleNativeIn(1000.0, Clock, [&Order]() { Order += TEXT("Z"); });
	Clock->CancelScheduled(Cancelled);
	Clock->AdvanceTime(300.0);
	TestTrue(TEXT("A jump fires what was due, in order, and nothing else"), Order == TEXT("AB"));
	TestEqual(TEXT("Each call sees its own time"), FiredAt - Start, 100.0, 0.5);

	Clock->PauseClock(TEXT("GameCheck"));
	const double Paused = Clock->GetGameTimeSeconds();
	Test.Tick(1.f);
	TestEqual(TEXT("A paused clock stands still"), Clock->GetGameTimeSeconds(), Paused, 0.001);
	Clock->ResumeClock(TEXT("GameCheck"));
	Test.Tick(1.f);
	TestTrue(TEXT("It goes on afterwards"), Clock->GetGameTimeSeconds() > Paused);

	const FGameClockSaveData Saved = Clock->GetSaveData();
	const int32 Day = Clock->GetDay();
	Clock->AdvanceTime(Clock->GetDayLengthSeconds());
	TestEqual(TEXT("A day later"), Clock->GetDay(), Day + 1);
	Clock->RestoreSaveData(Saved);
	TestEqual(TEXT("Back to the saved time"), Clock->GetGameTimeSeconds(), Saved.GameTimeSeconds, 0.001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckCoreEvents, "GameCheck.Core.Events", GameTest::Flags)
bool FGameCheckCoreEvents::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	UGameplayEventBus* Bus = Test.Begin(*this) ? Test.Game<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return false;
	}
	int32 Exact = 0;
	int32 Family = 0;
	const FDelegateHandle Handle = Bus->SubscribeNative(TAG_GameCheckCore_Parent, Bus, [&Exact](const FEventContext&) { ++Exact; });
	const FDelegateHandle FamilyHandle = Bus->SubscribeNative(TAG_GameCheckCore_Parent, Bus, [&Family](const FEventContext&) { ++Family; }, /*bIncludeChildTags*/ true);
	const FGameTestEvent Child(Test, TAG_GameCheckCore_Child);

	Bus->PublishEventWithDetails(TAG_GameCheckCore_Parent, nullptr, FGameplayTagContainer());
	Bus->PublishEventWithDetails(TAG_GameCheckCore_Child, nullptr, FGameplayTagContainer(), 12.f, TEXT("Name"));
	TestEqual(TEXT("Heard: this event only"), Exact, 1);
	TestEqual(TEXT("Heard: this event and its children"), Family, 2);
	TestEqual(TEXT("Heard: the child"), Child.Num(), 1);
	TestTrue(TEXT("The details came along"), Child.LastMagnitude() == 12.f && Child.LastName() == FName(TEXT("Name")));

	Bus->Unsubscribe(TAG_GameCheckCore_Parent, Handle);
	Bus->Unsubscribe(TAG_GameCheckCore_Parent, FamilyHandle);
	Bus->PublishEventWithDetails(TAG_GameCheckCore_Parent, nullptr, FGameplayTagContainer());
	TestTrue(TEXT("Silent once unsubscribed"), Exact == 1 && Family == 2);
	return true;
}

/** Every asset named in the Project Settings exists. Only warns: the content may not have been made yet. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckCoreSettingsContent, "GameCheck.Core.SettingsContent", GameTest::Flags)
bool FGameCheckCoreSettingsContent::RunTest(const FString& Parameters)
{
	int32 Named = 0;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		const UClass* Class = *It;
		if (!Class->IsChildOf(UDeveloperSettings::StaticClass()) || Class->HasAnyClassFlags(CLASS_Abstract))
		{
			continue;
		}
		for (TPropertyValueIterator<FSoftObjectProperty> Value(Class, Class->GetDefaultObject()); Value; ++Value)
		{
			const FSoftObjectPath Path = static_cast<const FSoftObjectPtr*>(Value.Value())->ToSoftObjectPath();
			const FString Package = Path.GetLongPackageName();
			if (!Package.StartsWith(TEXT("/Game/")))
			{
				continue;
			}
			++Named;
			if (!FPackageName::DoesPackageExist(Package))
			{
				AddWarning(FString::Printf(TEXT("Missing content: %s (%s, %s)"), *Package, *Class->GetName(), *Value.Key()->GetName()));
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d assets named in the settings"), Named));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
