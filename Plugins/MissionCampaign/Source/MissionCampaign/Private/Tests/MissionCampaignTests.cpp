#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "MissionCampaignDefinition.h"
#include "MissionCampaignSettings.h"
#include "MissionCampaignSubsystem.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "NativeGameplayTags.h"
#include "Beat/GameplayBeatSubsystem.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckCampaign_Home, "GameCheck.MissionCampaign.Home");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckCampaign_Job, "GameCheck.MissionCampaign.Job");

namespace MissionCampaignTests
{
	static const FName First(TEXT("First"));
	static const FName Next(TEXT("Next"));
	static const FName Aftermath(TEXT("Aftermath"));

	/** The settings of the project must not decide of these tests. */
	struct FSettings
	{
		TGuardValue<bool> Placed{ GetMutableDefault<UMissionCampaignSettings>()->bOnlyPlacedMissions, false };
		TGuardValue<bool> Idle{ GetMutableDefault<UMissionCampaignSettings>()->bStartWhenIdle, true };
	};

	static UMissionDefinition* MakeMission(FGameTestObjects& Objects)
	{
		UMissionDefinition* Mission = Objects.Make<UMissionDefinition>();
		Mission->StartAreaTag = TAG_GameCheckCampaign_Home;
		Mission->ReturnAreaTag = TAG_GameCheckCampaign_Home;
		Mission->ObjectiveTags.AddTag(TAG_GameCheckCampaign_Job);
		return Mission;
	}

	/** First; then Next if it was mended, Aftermath if it was lost. No waiting. */
	static UMissionCampaignDefinition* MakeCampaign(FGameTestObjects& Objects)
	{
		UMissionCampaignDefinition* Campaign = Objects.Make<UMissionCampaignDefinition>();
		Campaign->FirstDelaySeconds = 0.f;
		Campaign->BreathSeconds = FVector2D(1.0, 1.0);
		Campaign->IntervalSeconds = 100000.f; // only the end of one opens the next
		Campaign->MinIntervalSeconds = 0.f;
		Campaign->AftermathSeconds = 1.f;
		Campaign->LastChanceSeconds = 0.f;
		for (const FName Id : { First, Next, Aftermath })
		{
			FCampaignNode& Node = Campaign->Nodes.AddDefaulted_GetRef();
			Node.Id = Id;
			Node.Mission = MakeMission(Objects);
			if (Id != First)
			{
				FCampaignLink& Link = Node.After.AddDefaulted_GetRef();
				Link.Node = First;
				Link.Outcome = Id == Next ? ECampaignOutcome::Succeeded : ECampaignOutcome::Lost;
			}
		}
		return Campaign;
	}

	static FCampaignNodeStatus Find(const UMissionCampaignSubsystem& Subsystem, FName Id)
	{
		for (const FCampaignNodeStatus& Node : Subsystem.GetNodes())
		{
			if (Node.Id == Id)
			{
				return Node;
			}
		}
		return FCampaignNodeStatus();
	}

	static bool IsOpen(const UMissionCampaignSubsystem& Subsystem, FName Id)
	{
		return Find(Subsystem, Id).State == ECampaignNodeState::Open;
	}

	/** Another plugin may hold problems back (the pacing of the game): not here. */
	static void ForgetPacing(const FGameTestWorld& Test)
	{
		if (UGameplayBeatSubsystem* Beats = Test.World<UGameplayBeatSubsystem>())
		{
			Beats->OnAsk.Clear();
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckMissionCampaignChain, "GameCheck.MissionCampaign.Chain", GameTest::Flags)
bool FGameCheckMissionCampaignChain::RunTest(const FString& Parameters)
{
	using namespace MissionCampaignTests;
	const FSettings Settings;
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionCampaignSubsystem* Subsystem = Test.Begin(*this) ? Test.World<UMissionCampaignSubsystem>() : nullptr;
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	if (!Subsystem || !Missions)
	{
		return false;
	}
	ForgetPacing(Test);
	UMissionCampaignDefinition* Campaign = MakeCampaign(Objects);
	Subsystem->StartCampaign(Campaign);
	Test.Tick(4.f, 0.2f);
	TestTrue(TEXT("Only the first problem is open"), IsOpen(*Subsystem, First) && Subsystem->GetOpenCount() == 1);
	TestTrue(TEXT("Its mission runs"), Missions->IsMissionRunning() && Missions->GetActiveMission() == Campaign->Nodes[0].Mission.Get());

	Missions->CompleteObjective(TAG_GameCheckCampaign_Job);
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckCampaign_Home);
	TestTrue(TEXT("The mission is a success"), Missions->GetState() == EMissionRunState::Succeeded);
	Test.PassTime(60.0);
	Test.Tick(8.f, 0.2f);
	TestTrue(TEXT("The problem is closed, mended"), Find(*Subsystem, First).Outcome == ECampaignOutcome::Succeeded);
	TestTrue(TEXT("The next one follows"), IsOpen(*Subsystem, Next));
	TestFalse(TEXT("Not the one a loss would bring"), IsOpen(*Subsystem, Aftermath));
	TestEqual(TEXT("Nothing lost"), Subsystem->GetLosses(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckMissionCampaignLoss, "GameCheck.MissionCampaign.Loss", GameTest::Flags)
bool FGameCheckMissionCampaignLoss::RunTest(const FString& Parameters)
{
	using namespace MissionCampaignTests;
	const FSettings Settings;
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UMissionCampaignSubsystem* Subsystem = Test.Begin(*this) ? Test.World<UMissionCampaignSubsystem>() : nullptr;
	if (!Subsystem)
	{
		return false;
	}
	ForgetPacing(Test);
	UMissionCampaignDefinition* Campaign = MakeCampaign(Objects);
	Campaign->Nodes[0].WindowSeconds = 600.f;
	Subsystem->StartCampaign(Campaign);
	Test.Tick(4.f, 0.2f);
	TestTrue(TEXT("The first problem is open, for ten minutes at most"), IsOpen(*Subsystem, First) && Subsystem->GetTimeLeft(First) > 0.f && Subsystem->GetTimeLeft(First) <= 600.f);

	Test.PassTime(700.0);
	Test.Tick(3.f, 0.2f);
	TestTrue(TEXT("Too late: lost"), Find(*Subsystem, First).Outcome == ECampaignOutcome::Lost && Subsystem->GetLosses() == 1);
	Test.PassTime(60.0);
	Test.Tick(4.f, 0.2f);
	TestTrue(TEXT("What the loss brings follows"), IsOpen(*Subsystem, Aftermath));
	TestFalse(TEXT("Not what a success would"), IsOpen(*Subsystem, Next));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
