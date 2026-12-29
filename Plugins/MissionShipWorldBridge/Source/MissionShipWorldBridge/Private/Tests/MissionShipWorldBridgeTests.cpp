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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckMissionShipWorldBlackout, "GameCheck.MissionShipWorld.Blackout", GameTest::Flags)
bool FGameCheckMissionShipWorldBlackout::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	UMissionDefinition* Mission = Objects.Make<UMissionDefinition>();
	Mission->StartAreaTag = TAG_GameCheckMissionShip_Home;
	Mission->ReturnAreaTag = TAG_GameCheckMissionShip_Home;
	Mission->ObjectiveTags.AddTag(TAG_GameCheckMissionShip_Job);
	Mission->LinkedIncidentTag = ShipWorldTags::Incident_Power;
	Mission->LinkedSystem = ShipWorldTags::Incident_AffectsSystem_Power;
	Mission->LinkedZone = TAG_GameCheckMissionShip_Zone;

	// Before the world: the bridge reads them when the game begins.
	UMissionShipWorldBridgeSettings* Settings = GetMutableDefault<UMissionShipWorldBridgeSettings>();
	const TGuardValue<TArray<TSoftObjectPtr<UMissionDefinition>>> Linked(Settings->IncidentMissions, TArray<TSoftObjectPtr<UMissionDefinition>>{ TSoftObjectPtr<UMissionDefinition>(Mission) });
	const TGuardValue<bool> Placed(Settings->bOnlyPlacedMissions, false);
	const TGuardValue<bool> Idle(Settings->bStartWhenIdle, true);
	const TGuardValue<bool> Resolves(Settings->bSuccessResolvesIncident, true);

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

#endif // WITH_DEV_AUTOMATION_TESTS
