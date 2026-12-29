#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/SaveFrameworkSubsystem.h"
#include "CrewRelayStart.h"
#include "CrewRelaySubsystem.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Map/Events/IncidentManager.h"
#include "MissionAreaVolume.h"
#include "MissionCampaignSettings.h"
#include "MissionDefinition.h"
#include "MissionObjectiveComponent.h"
#include "MissionRunSubsystem.h"
#include "MissionShipWorldBridgeSettings.h"
#include "NativeGameplayTags.h"
#include "PlayerRecoveryMissionBridge.h"
#include "PlayerRecoverySettings.h"
#include "RepairPoint.h"
#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "ShipMissionTags.h"
#include "ShipWorldTags.h"
#include "Time/GameClockSubsystem.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckLoop_ControlRoom, "GameCheck.Loop.ControlRoom");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckLoop_Substation, "GameCheck.Loop.Substation");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckLoop_Relay, "GameCheck.Loop.Relay");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckLoop_OtherJob, "GameCheck.Loop.OtherJob");

namespace GameLoopTests
{
	static const FVector ControlRoom(0.f, 0.f, 0.f);
	static const FVector Substation(5000.f, 0.f, 0.f);
	static const FVector AtTheRelay(4900.f, 0.f, 0.f);

	/** The mission of a blackout, and the settings that tie it to the ship. Made before the world. */
	struct FBlackout
	{
		FGameTestObjects Objects;
		UMissionDefinition* Mission = MakeMission(Objects);
		UMissionShipWorldBridgeSettings* Settings = GetMutableDefault<UMissionShipWorldBridgeSettings>();
		TGuardValue<TArray<TSoftObjectPtr<UMissionDefinition>>> Linked{ Settings->IncidentMissions, TArray<TSoftObjectPtr<UMissionDefinition>>{ TSoftObjectPtr<UMissionDefinition>(Mission) } };
		TGuardValue<bool> Idle{ Settings->bStartWhenIdle, true };
		TGuardValue<bool> Resolves{ Settings->bSuccessResolvesIncident, true };
		// The campaign of the game would bring its own problems.
		TGuardValue<TSoftObjectPtr<UMissionCampaignDefinition>> NoCampaign{ GetMutableDefault<UMissionCampaignSettings>()->DefaultCampaign, TSoftObjectPtr<UMissionCampaignDefinition>() };

		static UMissionDefinition* MakeMission(FGameTestObjects& Objects)
		{
			UMissionDefinition* Made = Objects.Make<UMissionDefinition>();
			Made->StartAreaTag = TAG_GameCheckLoop_ControlRoom;
			Made->ReturnAreaTag = TAG_GameCheckLoop_ControlRoom;
			Made->ObjectiveTags.AddTag(TAG_GameCheckLoop_Relay);
			Made->LinkedIncidentTag = ShipWorldTags::Incident_Power;
			Made->LinkedSystem = ShipWorldTags::Incident_AffectsSystem_Power;
			Made->LinkedZone = TAG_GameCheckLoop_Substation;
			Made->Reward.Money = 200;
			return Made;
		}
	};

	/** The smallest level of the loop: a control room and a relay to mend fifty metres away. */
	static URepairPointComponent* BuildLevel(FGameTestWorld& Test)
	{
		Test.Spawn<AMissionAreaVolume>(ControlRoom, [](AMissionAreaVolume& Area) { Area.AreaTag = TAG_GameCheckLoop_ControlRoom; });
		const ARepairPoint* Relay = Test.Spawn<ARepairPoint>(Substation, [](ARepairPoint& Point)
		{
			Point.Repair->RepairTag = TAG_GameCheckLoop_Relay;
			Point.Repair->RepairSeconds = 4.f;
			FGameTestWorld::AddComponent<UMissionObjectiveComponent>(Point, [](UMissionObjectiveComponent& Objective) { Objective.ObjectiveTag = TAG_GameCheckLoop_Relay; });
		});
		if (URepairPointsSubsystem* Points = Test.World<URepairPointsSubsystem>())
		{
			Points->WorkSpeed.Unbind(); // four seconds for everybody
		}
		return Relay ? Relay->Repair.Get() : nullptr;
	}
}

/** What the game is about: a blackout, going there, mending, coming back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckLoopPowerCut, "GameCheck.Loop.PowerCut", GameTest::Flags)
bool FGameCheckLoopPowerCut::RunTest(const FString& Parameters)
{
	using namespace GameLoopTests;
	const FBlackout Blackout;
	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	UIncidentManager* Incidents = Test.Game<UIncidentManager>();
	URepairPointComponent* Relay = BuildLevel(Test);
	APawn* Player = Test.AddPlayer(ControlRoom);
	if (!Missions || !Incidents || !Relay || !Player)
	{
		AddError(TEXT("The level of the test could not be made."));
		return false;
	}
	const FGameTestEvent Reward(Test, TAG_Event_Mission_Reward);
	Test.Tick(1.5f);

	Incidents->CutPower(TAG_GameCheckLoop_Substation);
	Test.Tick(1.f);
	TestTrue(TEXT("1. The blackout brings its mission, the player is in the control room"), Missions->GetActiveMission() == Blackout.Mission && Missions->GetState() == EMissionRunState::Ready);
	TestTrue(TEXT("2. The relay is broken"), Relay->IsBroken());

	Player->SetActorLocation(AtTheRelay);
	Test.Tick(1.f);
	TestTrue(TEXT("3. Out of the control room: on the way"), Missions->GetState() == EMissionRunState::Outbound);

	TestTrue(TEXT("4. The repair starts"), Relay->StartRepair(Player));
	Test.Tick(5.f);
	TestTrue(TEXT("5. Mended, the way back is left"), !Relay->IsBroken() && Missions->GetState() == EMissionRunState::Returning);
	TestEqual(TEXT("6. Nothing paid yet"), Reward.Num(), 0);

	Player->SetActorLocation(ControlRoom);
	Test.Tick(1.f);
	TestTrue(TEXT("7. Back in the control room: success"), Missions->GetState() == EMissionRunState::Succeeded);
	TestFalse(TEXT("8. The light is back"), Incidents->IsPowerCut(TAG_GameCheckLoop_Substation));
	TestTrue(TEXT("9. The reward, once"), Reward.Num() == 1 && Reward.LastMagnitude() == 200.f);
	return true;
}

/** The player falls at the relay: the next one leaves the control room and finishes the job. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckLoopRelay, "GameCheck.Loop.Relay", GameTest::Flags)
bool FGameCheckLoopRelay::RunTest(const FString& Parameters)
{
	using namespace GameLoopTests;
	const FBlackout Blackout;
	UPlayerRecoverySettings* Recovery = GetMutableDefault<UPlayerRecoverySettings>();
	FCrewRelayFallbackMember Next;
	Next.CrewId = TEXT("GameCheckNext");
	const TGuardValue<TArray<FCrewRelayFallbackMember>> Roster(Recovery->FallbackRoster, TArray<FCrewRelayFallbackMember>{ Next });
	const TGuardValue<bool> Enabled(Recovery->bCrewRelayEnabled, true);

	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	UCrewRelaySubsystem* Relays = Test.World<UCrewRelaySubsystem>();
	URepairPointComponent* Relay = BuildLevel(Test);
	Test.Spawn<ACrewRelayStart>(ControlRoom);
	APawn* First = Test.AddPlayer(ControlRoom);
	if (!Missions || !Relays || !Relay || !First)
	{
		AddError(TEXT("The level of the test could not be made."));
		return false;
	}
	Relays->SetRosterProvider(nullptr);
	Test.Tick(1.5f);

	Test.Game<UIncidentManager>()->CutPower(TAG_GameCheckLoop_Substation);
	Test.Tick(1.f);
	First->SetActorLocation(AtTheRelay);
	Test.Tick(1.f);
	Relay->StartRepair(First);
	Test.Tick(2.f);
	TestTrue(TEXT("A mission in progress allows the relay"), Relays->HandlePlayerDown(First));
	Test.Tick(Recovery->RelayFadeOutTime + Recovery->RelayBlackScreenTime + 1.f);

	APawn* Second = Test.GetPlayer()->GetPawn();
	if (!TestTrue(TEXT("Another crew member takes over"), Second && Second != First))
	{
		return true;
	}
	TestTrue(TEXT("The mission goes on"), Missions->GetActiveMission() == Blackout.Mission && Missions->IsMissionRunning());
	TestTrue(TEXT("The repair stopped with the one who fell"), Relay->IsBroken() && !Relay->IsRepairing());

	Second->SetActorLocation(AtTheRelay);
	Test.Tick(1.f);
	Relay->StartRepair(Second);
	Test.Tick(5.f);
	Second->SetActorLocation(ControlRoom);
	Test.Tick(1.f);
	TestTrue(TEXT("The second one finishes it"), Missions->GetState() == EMissionRunState::Succeeded);
	TestTrue(TEXT("The body still waits to be brought back"), Relays->GetDownedBodies().Contains(First));
	return true;
}

/** The player falls on the way back: the repair log stays on the body, the next one fetches it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckLoopRepairLog, "GameCheck.Loop.RepairLog", GameTest::Flags)
bool FGameCheckLoopRepairLog::RunTest(const FString& Parameters)
{
	using namespace GameLoopTests;
	const FBlackout Blackout;
	UPlayerRecoverySettings* Recovery = GetMutableDefault<UPlayerRecoverySettings>();
	FCrewRelayFallbackMember Next;
	Next.CrewId = TEXT("GameCheckNext");
	const TGuardValue<TArray<FCrewRelayFallbackMember>> Roster(Recovery->FallbackRoster, TArray<FCrewRelayFallbackMember>{ Next });
	const TGuardValue<bool> Enabled(Recovery->bCrewRelayEnabled, true);
	const TGuardValue<FName> Starting(Recovery->StartingCrewId, TEXT("GameCheckFirst"));
	const TGuardValue<bool> LogStays(GetMutableDefault<URepairLogSettings>()->bLogStaysOnBody, true);

	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	UCrewRelaySubsystem* Relays = Test.World<UCrewRelaySubsystem>();
	URepairPointComponent* Relay = BuildLevel(Test);
	Test.Spawn<ACrewRelayStart>(ControlRoom);
	APawn* First = Test.AddPlayer(ControlRoom);
	if (!Missions || !Relays || !Relay || !First)
	{
		AddError(TEXT("The level of the test could not be made."));
		return false;
	}
	Relays->SetRosterProvider(nullptr);
	Test.Tick(1.5f);

	Test.Game<UIncidentManager>()->CutPower(TAG_GameCheckLoop_Substation);
	Test.Tick(1.f);
	First->SetActorLocation(AtTheRelay);
	Test.Tick(1.f);
	Relay->StartRepair(First);
	Test.Tick(5.f);
	TestTrue(TEXT("Mended, the way back is left"), Missions->GetState() == EMissionRunState::Returning);
	TestTrue(TEXT("The relay is allowed on the way back"), Relays->HandlePlayerDown(First));
	Test.Tick(Recovery->RelayFadeOutTime + Recovery->RelayBlackScreenTime + 2.f);

	APawn* Second = Test.GetPlayer()->GetPawn();
	if (!TestTrue(TEXT("Another crew member takes over"), Second && Second != First))
	{
		return true;
	}
	TestTrue(TEXT("In the control room without the log: not finished"), Missions->IsPlayerHome() && Missions->GetState() == EMissionRunState::Returning);
	FMissionReturnHold Hold;
	TestTrue(TEXT("The game says where the log is"), Missions->GetReturnHold(Hold) && Hold.Location.IsSet() && !Hold.Text.IsEmpty());

	Second->SetActorLocation(AtTheRelay);
	Test.Tick(1.5f);
	TestTrue(TEXT("Taken by going near the body"), Missions->GetReturnHolder().IsNone() && Missions->GetState() == EMissionRunState::Returning);
	Second->SetActorLocation(ControlRoom);
	Test.Tick(1.f);
	TestTrue(TEXT("Back with it: success"), Missions->GetState() == EMissionRunState::Succeeded);
	return true;
}

/** The real file, written by one game and read by another: closing the game and coming back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckLoopSave, "GameCheck.Loop.SaveAndResume", GameTest::Flags)
bool FGameCheckLoopSave::RunTest(const FString& Parameters)
{
	using namespace GameLoopTests;
	static const FString Slot(TEXT("GameCheckLoop"));
	static const FName Agent(TEXT("GameCheckLoopAgent"));
	FBlackout Blackout;
	UMissionDefinition* Waiting = Blackout.Objects.Make<UMissionDefinition>();
	Waiting->ObjectiveTags.AddTag(TAG_GameCheckLoop_OtherJob);
	UDispatchAgentProfile* Profile = Blackout.Objects.Make<UDispatchAgentProfile>();
	Profile->AgentId = Agent;
	UDispatchMissionDefinition* Errand = Blackout.Objects.Make<UDispatchMissionDefinition>();
	Errand->missionId = TEXT("GameCheckLoopErrand");
	Errand->bScaleTravelWithZoneDistance = false;
	Errand->travelDurationRangeSec = FVector2D(100000.0, 100000.0);

	double SavedTime = 0.0;
	float SavedElapsed = 0.f;
	{
		FGameTestWorld Test;
		if (!Test.Begin(*this))
		{
			return false;
		}
		USaveFrameworkSubsystem* Saves = Test.Game<USaveFrameworkSubsystem>();
		UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
		UDispatchSubsystem* Dispatch = Test.Game<UDispatchSubsystem>();
		UGameClockSubsystem* Clock = Test.Game<UGameClockSubsystem>();
		if (!Saves || !Missions || !Dispatch || !Clock || Saves->GetFileSlot(Slot) == Slot)
		{
			AddError(TEXT("The systems are not there, or the test would write over a real save."));
			return false;
		}
		Saves->DeleteSave(Slot);
		BuildLevel(Test);
		Test.AddPlayer(ControlRoom);
		Test.Tick(1.5f);
		Test.Game<UIncidentManager>()->CutPower(TAG_GameCheckLoop_Substation);
		Test.Tick(1.f);
		Missions->OfferMission(Waiting);
		Dispatch->SetZoneService(nullptr);
		Dispatch->RegisterAgentProfile(Profile, true);
		Dispatch->AcceptOffer(Dispatch->CreateOffer(Errand), { Agent });
		TestTrue(TEXT("Before: a mission, another on the dashboard, somebody out"), Missions->GetActiveMission() == Blackout.Mission && Missions->IsMissionOffered(Waiting) && Dispatch->IsAgentBusy(Agent));
		Missions->AdvanceClock(300.f);
		SavedTime = Clock->GetGameTimeSeconds();
		SavedElapsed = Missions->GetElapsedTime();
		Saves->SaveGame(Slot);
		if (!TestTrue(TEXT("The game is saved"), Saves->DoesSaveExist(Slot)))
		{
			return true;
		}
	}

	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	const URepairPointComponent* Relay = BuildLevel(Test);
	APawn* Player = Test.AddPlayer(ControlRoom);
	Test.Tick(1.5f);
	USaveFrameworkSubsystem* Saves = Test.Game<USaveFrameworkSubsystem>();
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	TestFalse(TEXT("A new game knows nothing of it"), Missions->IsMissionRunning() || Missions->IsMissionOffered(Waiting));
	Saves->LoadGame(Slot);
	TestEqual(TEXT("The time of the ship"), Test.Game<UGameClockSubsystem>()->GetGameTimeSeconds(), SavedTime, 1.0);
	Test.Tick(1.f);
	TestTrue(TEXT("The blackout"), Test.Game<UIncidentManager>()->IsPowerCut(TAG_GameCheckLoop_Substation));
	TestTrue(TEXT("The mission in progress"), Missions->IsMissionRunning() && Missions->GetActiveMission() == Blackout.Mission);
	TestTrue(TEXT("With the time already lost"), Missions->GetElapsedTime() >= SavedElapsed - 1.f);
	TestTrue(TEXT("The one on the dashboard"), Missions->IsMissionOffered(Waiting));
	TestTrue(TEXT("The crew member who was out"), Test.Game<UDispatchSubsystem>()->IsAgentBusy(Agent));
	TestTrue(TEXT("The relay still to mend"), Relay && Relay->IsBroken());

	// And it can be finished.
	Player->SetActorLocation(AtTheRelay);
	Test.Tick(1.f);
	Missions->CompleteObjective(TAG_GameCheckLoop_Relay);
	Player->SetActorLocation(ControlRoom);
	Test.Tick(1.f);
	TestTrue(TEXT("The mission can still be won"), Missions->GetState() == EMissionRunState::Succeeded);
	Saves->DeleteSave(Slot);
	return true;
}

/** A day on board with everything the project has switched on. An error in the log fails a test: that is what this one looks for. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckLoopDay, "GameCheck.Loop.Day", GameTest::Flags)
bool FGameCheckLoopDay::RunTest(const FString& Parameters)
{
	using namespace GameLoopTests;
	FGameTestWorld Test;
	const UGameClockSubsystem* Clock = Test.Begin(*this) ? Test.Game<UGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		return false;
	}
	BuildLevel(Test);
	Test.AddPlayer(ControlRoom);
	const int32 Day = Clock->GetDay();
	for (int32 Hour = 0; Hour < 24; ++Hour)
	{
		Test.PassTime(Clock->HoursToGameSeconds(1.f));
		Test.Tick(1.f, 0.1f);
	}
	TestTrue(TEXT("The day has passed"), Clock->GetDay() > Day);
	AddInfo(FString::Printf(TEXT("%d incidents on board after a day"), Test.Game<UIncidentManager>()->GetActiveIncidents().Num()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
