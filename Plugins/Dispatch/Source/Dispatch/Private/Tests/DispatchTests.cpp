#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckDispatch_Scrap, "GameCheck.Dispatch.Scrap");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckDispatch_Water, "GameCheck.Dispatch.Water");

namespace DispatchTests
{
	static const FName Agent(TEXT("GameCheckAgent"));

	/** Dispatch without the zones, the crew and the offers of the project. */
	static UDispatchSubsystem* Begin(FGameTestWorld& Test, FAutomationTestBase& Report)
	{
		UDispatchSubsystem* Dispatch = Test.Begin(Report) ? Test.Game<UDispatchSubsystem>() : nullptr;
		if (Dispatch)
		{
			Dispatch->SetZoneService(nullptr);
			Dispatch->SetOfferSpawning(false, FVector2D(1000.0, 1000.0));
		}
		return Dispatch;
	}

	static void AddAgent(UDispatchSubsystem& Dispatch, FGameTestObjects& Objects)
	{
		UDispatchAgentProfile* Profile = Objects.Make<UDispatchAgentProfile>();
		Profile->AgentId = Agent;
		Dispatch.RegisterAgentProfile(Profile, true);
	}

	/** 10 s to go, 10 s of work, 10 s to come back, and Chance01 to succeed: 1 always, 0 never. */
	static UDispatchMissionDefinition* MakeMission(FGameTestObjects& Objects, float Chance01)
	{
		UDispatchMissionDefinition* Mission = Objects.Make<UDispatchMissionDefinition>();
		Mission->missionId = TEXT("GameCheckMission");
		Mission->successModel.minAgents = 1;
		Mission->successModel.maxAgents = 1;
		Mission->successModel.clampMin01 = Chance01;
		Mission->successModel.clampMax01 = Chance01;
		Mission->offerTimeLimitMinSec = 300.f;
		Mission->offerTimeLimitMaxSec = 300.f;
		Mission->monsterChanceRange10 = FIntPoint(0, 0);
		Mission->lootChanceRange10 = FIntPoint(0, 0);
		Mission->complicationChanceRange10 = FIntPoint(0, 0);
		Mission->travelDurationRangeSec = FVector2D(10.0, 10.0);
		Mission->workDurationRangeSec = FVector2D(10.0, 10.0);
		Mission->returnDurationRangeSec = FVector2D(10.0, 10.0);
		Mission->bScaleTravelWithZoneDistance = false;
		Mission->baseDanger01 = 0.f;
		Mission->bonusFindAmount = 0.f;
		FDispatchRewardEntry& Reward = Mission->rewards.AddDefaulted_GetRef();
		Reward.Resource = TAG_GameCheckDispatch_Scrap;
		Reward.AmountRange = FVector2D(5.0, 5.0);
		Reward.bTakeFromTargetZone = false;
		return Mission;
	}

	static EDispatchMissionOutcome OutcomeOf(const UDispatchSubsystem& Dispatch, const FGuid& MissionId)
	{
		for (const FDispatchMissionReport& Report : Dispatch.GetReports())
		{
			if (Report.MissionId == MissionId)
			{
				return Report.Outcome;
			}
		}
		return EDispatchMissionOutcome::None;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckDispatchMission, "GameCheck.Dispatch.Mission", GameTest::Flags)
bool FGameCheckDispatchMission::RunTest(const FString& Parameters)
{
	using namespace DispatchTests;
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UDispatchSubsystem* Dispatch = Begin(Test, *this);
	if (!Dispatch)
	{
		return false;
	}
	AddAgent(*Dispatch, Objects);
	const float Before = Dispatch->GetStockpileAmount(TAG_GameCheckDispatch_Scrap);

	const FGuid Offer = Dispatch->CreateOffer(MakeMission(Objects, 1.f));
	const FGuid Mission = Dispatch->AcceptOffer(Offer, { Agent });
	if (!TestTrue(TEXT("The crew member can be sent"), Offer.IsValid() && Mission.IsValid()))
	{
		return true;
	}
	TestTrue(TEXT("Out: cannot be sent twice"), Dispatch->IsAgentBusy(Agent) && !Dispatch->GetAvailableAgents().Contains(Agent));
	Dispatch->AdvanceTime(5.f);
	TestTrue(TEXT("Not back yet"), OutcomeOf(*Dispatch, Mission) == EDispatchMissionOutcome::None);
	Dispatch->AdvanceTime(300.f);
	TestTrue(TEXT("Success"), OutcomeOf(*Dispatch, Mission) == EDispatchMissionOutcome::Success);
	TestEqual(TEXT("What was found is in the stores"), Dispatch->GetStockpileAmount(TAG_GameCheckDispatch_Scrap) - Before, 5.f, 0.01f);
	TestFalse(TEXT("The crew member is home"), Dispatch->IsAgentBusy(Agent));

	UDispatchMissionDefinition* Hopeless = MakeMission(Objects, 0.f);
	const TGuardValue<float> NoPartial(GetMutableDefault<UDispatchSettings>()->PartialSuccessBand01, 0.f);
	const FGuid Lost = Dispatch->AcceptOffer(Dispatch->CreateOffer(Hopeless), { Agent });
	Dispatch->AdvanceTime(300.f);
	TestTrue(TEXT("A failure is told"), OutcomeOf(*Dispatch, Lost) == EDispatchMissionOutcome::Failure);
	TestEqual(TEXT("And brings nothing"), Dispatch->GetStockpileAmount(TAG_GameCheckDispatch_Scrap) - Before, 5.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckDispatchSave, "GameCheck.Dispatch.Save", GameTest::Flags)
bool FGameCheckDispatchSave::RunTest(const FString& Parameters)
{
	using namespace DispatchTests;
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UDispatchSubsystem* Dispatch = Begin(Test, *this);
	if (!Dispatch)
	{
		return false;
	}
	AddAgent(*Dispatch, Objects);
	const FGuid Mission = Dispatch->AcceptOffer(Dispatch->CreateOffer(MakeMission(Objects, 1.f)), { Agent });
	const FGuid Waiting = Dispatch->CreateOffer(MakeMission(Objects, 1.f));
	Dispatch->AdvanceTime(5.f);
	const float Before = Dispatch->GetStockpileAmount(TAG_GameCheckDispatch_Scrap);
	const FDispatchSaveData Saved = Dispatch->ExportSaveData();

	const auto IsOffered = [Dispatch, &Waiting]()
	{
		return Dispatch->GetOffers().ContainsByPredicate([&Waiting](const FDispatchMissionOffer& Offer) { return Offer.offerId == Waiting; });
	};
	TestTrue(TEXT("Another trip is on offer"), Waiting.IsValid() && IsOffered());
	Dispatch->AdvanceTime(300.f);
	TestFalse(TEXT("It expired"), IsOffered());
	Dispatch->ImportSaveData(Saved);
	TestTrue(TEXT("The offer is back with the save"), IsOffered());
	FDispatchActiveMission Running;
	TestTrue(TEXT("The team is out again"), Dispatch->TryGetActiveMission(Mission, Running) && Dispatch->IsAgentBusy(Agent));
	TestEqual(TEXT("What it had brought is taken back"), Dispatch->GetStockpileAmount(TAG_GameCheckDispatch_Scrap), Before, 0.01f);
	Dispatch->AdvanceTime(300.f);
	TestTrue(TEXT("And its mission ends"), OutcomeOf(*Dispatch, Mission) == EDispatchMissionOutcome::Success);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckDispatchSupplies, "GameCheck.Dispatch.Supplies", GameTest::Flags)
bool FGameCheckDispatchSupplies::RunTest(const FString& Parameters)
{
	using namespace DispatchTests;
	FDispatchUpkeepRule Water;
	Water.Resource = TAG_GameCheckDispatch_Water;
	Water.PerAgentPerDay = 2.f;
	const TGuardValue<TArray<FDispatchUpkeepRule>> Rules(GetMutableDefault<UDispatchSettings>()->UpkeepRules, TArray<FDispatchUpkeepRule>{ Water });
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UDispatchSubsystem* Dispatch = Begin(Test, *this);
	if (!Dispatch)
	{
		return false;
	}
	AddAgent(*Dispatch, Objects);
	Dispatch->TakeFromStockpile(TAG_GameCheckDispatch_Water, 100000.f);
	TestEqual(TEXT("The stores never go below zero"), Dispatch->GetStockpileAmount(TAG_GameCheckDispatch_Water), 0.f);
	Dispatch->AddToStockpile(TAG_GameCheckDispatch_Water, 100.f);
	const float Days = Dispatch->GetDaysOfSupply(TAG_GameCheckDispatch_Water);
	TestTrue(TEXT("The days left are known"), Days > 0.f && Days <= 50.f);
	Dispatch->SetUpkeepMultiplier(TEXT("GameCheck"), TAG_GameCheckDispatch_Water, 0.5f);
	TestEqual(TEXT("Half the use, twice the days"), Dispatch->GetDaysOfSupply(TAG_GameCheckDispatch_Water), Days * 2.f, 0.1f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
