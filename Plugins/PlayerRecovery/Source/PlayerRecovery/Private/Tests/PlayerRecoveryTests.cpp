#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CrewMemberComponent.h"
#include "CrewRelayStart.h"
#include "CrewRelaySubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "PlayerRecoverySettings.h"
#include "RecoveryComponent.h"
#include "RecoveryPoint.h"
#include "Time/GameClockSubsystem.h"

namespace PlayerRecoveryTests
{
	static const FName Player(TEXT("GameCheckPlayer"));
	static const FName Second(TEXT("GameCheckSecond"));

	/** A crew of two, the first one played, a relay as soon as it is asked for. */
	struct FSettings
	{
		UPlayerRecoverySettings* Settings = GetMutableDefault<UPlayerRecoverySettings>();
		TGuardValue<bool> Enabled{ Settings->bCrewRelayEnabled, true };
		TGuardValue<FName> Starting{ Settings->StartingCrewId, Player };
		TGuardValue<float> FadeOut{ Settings->RelayFadeOutTime, 0.5f };
		TGuardValue<float> Black{ Settings->RelayBlackScreenTime, 0.5f };
		TGuardValue<TArray<FCrewRelayFallbackMember>> Roster{ Settings->FallbackRoster, MakeRoster() };

		static TArray<FCrewRelayFallbackMember> MakeRoster()
		{
			TArray<FCrewRelayFallbackMember> Members;
			Members.AddDefaulted_GetRef().CrewId = Player;
			Members.AddDefaulted_GetRef().CrewId = Second;
			return Members;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckPlayerRecoveryRelay, "GameCheck.PlayerRecovery.Relay", GameTest::Flags)
bool FGameCheckPlayerRecoveryRelay::RunTest(const FString& Parameters)
{
	using namespace PlayerRecoveryTests;
	const FSettings Settings;
	FGameTestWorld Test;
	UCrewRelaySubsystem* Relay = Test.Begin(*this) ? Test.World<UCrewRelaySubsystem>() : nullptr;
	if (!Relay)
	{
		return false;
	}
	Relay->SetRosterProvider(nullptr); // the crew of these settings, not the one of the game
	Relay->SetRelayAllowed(TEXT("GameCheck"), true);
	Test.Spawn<ACrewRelayStart>(FVector(2000.f, 0.f, 0.f));
	ARecoveryPoint* Infirmary = Test.Spawn<ARecoveryPoint>(FVector(3000.f, 0.f, 0.f));
	APawn* First = Test.AddPlayer();
	if (!First || !Infirmary)
	{
		return false;
	}

	TestTrue(TEXT("Somebody takes over"), Relay->HandlePlayerDown(First));
	TestTrue(TEXT("The one who fell stays there"), Relay->GetDownedBodies().Contains(First));
	Test.Tick(2.f);
	APawn* Next = Test.GetPlayer()->GetPawn();
	TestTrue(TEXT("The player has another body"), Next && Next != First && !Relay->IsRelayInProgress());
	TestTrue(TEXT("The one of the next crew member"), Relay->GetControlledCrewId() == Second);
	TestTrue(TEXT("Who comes from the relay start"), Next && FVector::Dist(Next->GetActorLocation(), FVector(2000.f, 0.f, 0.f)) < 500.f);
	if (!Next || Next == First)
	{
		return true;
	}

	TestFalse(TEXT("Nobody left after that one"), Relay->CanRelay(Next));
	TestTrue(TEXT("The body is brought back"), Relay->RecoverBody(First, Infirmary));
	TestFalse(TEXT("It is no longer on the floor"), Relay->GetDownedBodies().Contains(First));
	TestTrue(TEXT("Saved: can take over in turn"), Relay->CanRelay(Next));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckPlayerRecoveryInfirmary, "GameCheck.PlayerRecovery.Infirmary", GameTest::Flags)
bool FGameCheckPlayerRecoveryInfirmary::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	const UGameClockSubsystem* Clock = Test.Begin(*this) ? Test.Game<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return false;
	}
	Test.Spawn<ARecoveryPoint>(FVector(3000.f, 0.f, 0.f));
	APawn* Player = Test.AddPlayer();
	URecoveryComponent* Recovery = URecoveryComponent::FindOrAdd(Player);
	if (!Recovery)
	{
		return false;
	}
	Recovery->FadeOutTime = 0.5f;
	Recovery->BlackScreenTime = 0.5f;
	Recovery->FadeInTime = 0.5f;
	Recovery->HoursLost = 6.f;
	const double Before = Clock->GetGameTimeSeconds();
	Recovery->StartRecovery();
	TestTrue(TEXT("Knocked out"), Recovery->IsRecovering());
	Test.Tick(3.f);
	TestFalse(TEXT("Awake"), Recovery->IsRecovering());
	TestTrue(TEXT("In the infirmary"), FVector::Dist(Player->GetActorLocation(), FVector(3000.f, 0.f, 0.f)) < 300.f);
	TestTrue(TEXT("Six hours later"), Clock->GetGameTimeSeconds() - Before >= Clock->HoursToGameSeconds(6.f));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
