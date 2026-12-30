#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Map/Events/IncidentManager.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "MissionShipWorldBridgeSettings.h"
#include "NativeGameplayTags.h"
#include "ShipWorldTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMissionShip_Home, "GameCheck.MissionShipWorld.Home");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMissionShip_Zone, "GameCheck.MissionShipWorld.Zone");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckMissionShip_Job, "GameCheck.MissionShipWorld.Job");

namespace MissionShipWorldBridgeTests
{
	/** A mission tied to a blackout. Made before the world: the bridge reads the settings when the game begins. */
	struct FBlackout
	{
		FGameTestObjects Objects;
		UMissionDefinition* Mission = MakeMission(Objects);
		UMissionShipWorldBridgeSettings* Settings = GetMutableDefault<UMissionShipWorldBridgeSettings>();
		TGuardValue<TArray<TSoftObjectPtr<UMissionDefinition>>> Linked{ Settings->IncidentMissions, TArray<TSoftObjectPtr<UMissionDefinition>>{ TSoftObjectPtr<UMissionDefinition>(Mission) } };
		TGuardValue<bool> Placed{ Settings->bOnlyPlacedMissions, false };
		TGuardValue<bool> Idle{ Settings->bStartWhenIdle, true };
		TGuardValue<bool> Resolves{ Settings->bSuccessResolvesIncident, true };

		static UMissionDefinition* MakeMission(FGameTestObjects& Objects)
		{
			UMissionDefinition* Made = Objects.Make<UMissionDefinition>();
			Made->StartAreaTag = TAG_GameCheckMissionShip_Home;
			Made->ReturnAreaTag = TAG_GameCheckMissionShip_Home;
			Made->ObjectiveTags.AddTag(TAG_GameCheckMissionShip_Job);
			Made->LinkedIncidentTag = ShipWorldTags::Incident_Power;
			Made->LinkedSystem = ShipWorldTags::Incident_AffectsSystem_Power;
			Made->LinkedZone = TAG_GameCheckMissionShip_Zone;
			return Made;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckMissionShipWorldBlackout, "GameCheck.MissionShipWorld.Blackout", GameTest::Flags)
bool FGameCheckMissionShipWorldBlackout::RunTest(const FString& Parameters)
{
	const MissionShipWorldBridgeTests::FBlackout Blackout;
	UMissionDefinition* Mission = Blackout.Mission;
	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	UIncidentManager* Incidents = Test.Game<UIncidentManager>();
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMissionShip_Home);

	Incidents->CutPower(TAG_GameCheckMissionShip_Zone);
	Test.Tick(0.5f);
	TestTrue(TEXT("The blackout brings its mission"), Missions->IsMissionRunning() && Missions->GetActiveMission() == Mission);

	Missions->FailMission();
	Test.Tick(0.5f);
	TestTrue(TEXT("Failed, still dark: offered again"), Missions->IsMissionOffered(Mission) && Incidents->IsPowerCut(TAG_GameCheckMissionShip_Zone));

	Missions->TakeMission(Mission);
	Missions->NotifyPlayerLeftArea(TAG_GameCheckMissionShip_Home);
	Missions->CompleteObjective(TAG_GameCheckMissionShip_Job);
	TestTrue(TEXT("Dark until the return"), Incidents->IsPowerCut(TAG_GameCheckMissionShip_Zone));
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMissionShip_Home);
	Test.Tick(0.5f);
	TestTrue(TEXT("Success"), Missions->GetState() == EMissionRunState::Succeeded);
	TestFalse(TEXT("The light is back"), Incidents->IsPowerCut(TAG_GameCheckMissionShip_Zone));

	Incidents->CutPower(TAG_GameCheckMissionShip_Zone);
	Test.Tick(0.5f);
	Missions->PostponeMission();
	TestTrue(TEXT("A new blackout, left for later"), Missions->IsMissionOffered(Mission));
	Incidents->RestorePower(TAG_GameCheckMissionShip_Zone);
	Test.Tick(0.5f);
	TestFalse(TEXT("Mended by somebody else: taken off the dashboard"), Missions->IsMissionOffered(Mission) || Missions->IsMissionRunning());
	return true;
}

/** The repair ends the blackout at once; another one starts on the way back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckMissionShipWorldNewProblem, "GameCheck.MissionShipWorld.NewProblem", GameTest::Flags)
bool FGameCheckMissionShipWorldNewProblem::RunTest(const FString& Parameters)
{
	const MissionShipWorldBridgeTests::FBlackout Blackout;
	UMissionDefinition* Mission = Blackout.Mission;
	Mission->bObjectivesEndIncident = true;
	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	UMissionRunSubsystem* Missions = Test.World<UMissionRunSubsystem>();
	UIncidentManager* Incidents = Test.Game<UIncidentManager>();
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMissionShip_Home);
	Incidents->CutPower(TAG_GameCheckMissionShip_Zone);
	Test.Tick(0.5f);
	Missions->NotifyPlayerLeftArea(TAG_GameCheckMissionShip_Home);
	Missions->CompleteObjective(TAG_GameCheckMissionShip_Job);
	TestTrue(TEXT("Mended: light before the return"), Missions->GetState() == EMissionRunState::Returning && !Incidents->IsPowerCut(TAG_GameCheckMissionShip_Zone));

	Incidents->CutPower(TAG_GameCheckMissionShip_Zone);
	Test.Tick(0.5f);
	TestTrue(TEXT("A new blackout does not undo the repair"), Missions->GetState() == EMissionRunState::Returning);
	Missions->NotifyPlayerEnteredArea(TAG_GameCheckMissionShip_Home);
	TestTrue(TEXT("Success"), Missions->GetState() == EMissionRunState::Succeeded);
	Test.Tick(0.5f);
	TestTrue(TEXT("The walk back does not mend the new one"), Incidents->IsPowerCut(TAG_GameCheckMissionShip_Zone));
	TestTrue(TEXT("Its mission comes"), Missions->IsMissionOffered(Mission) || (Missions->IsMissionRunning() && Missions->GetActiveMission() == Mission));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
