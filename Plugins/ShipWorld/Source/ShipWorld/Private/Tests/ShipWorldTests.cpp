#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Map/Events/IncidentDefinition.h"
#include "Map/Events/IncidentManager.h"
#include "NativeGameplayTags.h"
#include "ShipWorldTags.h"
#include "StructUtils/InstancedStruct.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckShip_Fire, "GameCheck.ShipWorld.Fire");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckShip_Deck, "GameCheck.ShipWorld.Deck");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckShip_Room, "GameCheck.ShipWorld.Deck.Room");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckShip_Hold, "GameCheck.ShipWorld.Hold");

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipWorldPower, "GameCheck.ShipWorld.Power", GameTest::Flags)
bool FGameCheckShipWorldPower::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	UIncidentManager* Incidents = Test.Begin(*this) ? Test.Game<UIncidentManager>() : nullptr;
	if (!Incidents)
	{
		return false;
	}
	TestFalse(TEXT("The current is on at first"), Incidents->IsPowerCut(TAG_GameCheckShip_Deck));
	const FGuid Cut = Incidents->CutPower(TAG_GameCheckShip_Deck);
	TestTrue(TEXT("Cut in the zone"), Cut.IsValid() && Incidents->IsPowerCut(TAG_GameCheckShip_Deck));
	TestTrue(TEXT("And in the rooms of the zone"), Incidents->IsPowerCut(TAG_GameCheckShip_Room));
	TestFalse(TEXT("Not elsewhere"), Incidents->IsPowerCut(TAG_GameCheckShip_Hold));
	TestTrue(TEXT("A second cut changes nothing"), Incidents->CutPower(TAG_GameCheckShip_Deck) == Cut);
	TestEqual(TEXT("One incident restored"), Incidents->RestorePower(TAG_GameCheckShip_Deck), 1);
	TestFalse(TEXT("The current is back"), Incidents->IsPowerCut(TAG_GameCheckShip_Room));

	// A fire that cuts the power: no breaker puts it out.
	FShipIncident Fire;
	Fire.IncidentTag = TAG_GameCheckShip_Fire;
	Fire.AffectedZone = TAG_GameCheckShip_Deck;
	Fire.AffectedSystems.AddTag(ShipWorldTags::Incident_AffectsSystem_Power);
	const FGuid FireId = Incidents->TriggerIncident(Fire);
	TestTrue(TEXT("Dark because of the fire"), Incidents->IsPowerCut(TAG_GameCheckShip_Deck) && !Incidents->CanRestorePower(TAG_GameCheckShip_Deck));
	TestEqual(TEXT("Nothing the breakers can restore"), Incidents->RestorePower(TAG_GameCheckShip_Deck), 0);
	TestTrue(TEXT("It still burns"), Incidents->HasActiveIncident(TAG_GameCheckShip_Fire, TAG_GameCheckShip_Deck));
	Incidents->ResolveIncident(FireId);
	TestFalse(TEXT("Light again once it is out"), Incidents->IsPowerCut(TAG_GameCheckShip_Deck));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipWorldEscalation, "GameCheck.ShipWorld.Escalation", GameTest::Flags)
bool FGameCheckShipWorldEscalation::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UIncidentManager* Incidents = Test.Begin(*this) ? Test.Game<UIncidentManager>() : nullptr;
	if (!Incidents)
	{
		return false;
	}
	UIncidentDefinition* Fire = Objects.Make<UIncidentDefinition>();
	Fire->IncidentTag = TAG_GameCheckShip_Fire;
	Fire->bTriggersAlarm = false;
	FIncidentEscalationStage& Stage = Fire->Escalation.AddDefaulted_GetRef();
	Stage.AfterSeconds = 600.f;
	Stage.Severity = EShipIncidentSeverity::Critical;
	Stage.SpreadToZones.AddTag(TAG_GameCheckShip_Hold);

	const FGuid Id = Incidents->TriggerIncidentFromDefinition(Fire, TAG_GameCheckShip_Deck);
	Test.PassTime(300.0);
	FShipIncident Now;
	TestTrue(TEXT("Still small after five minutes"), Incidents->GetIncident(Id, Now) && Now.Severity == EShipIncidentSeverity::Minor);
	TestFalse(TEXT("And in one place"), Incidents->HasActiveIncident(TAG_GameCheckShip_Fire, TAG_GameCheckShip_Hold));
	Test.PassTime(400.0);
	TestTrue(TEXT("Critical once left alone"), Incidents->GetIncident(Id, Now) && Now.Severity == EShipIncidentSeverity::Critical);
	TestTrue(TEXT("It spread"), Incidents->HasActiveIncident(TAG_GameCheckShip_Fire, TAG_GameCheckShip_Hold));

	Incidents->ResolveIncident(Id);
	TestFalse(TEXT("Resolved where it began"), Incidents->HasActiveIncident(TAG_GameCheckShip_Fire, TAG_GameCheckShip_Deck));
	TestFalse(TEXT("And where it spread"), Incidents->HasActiveIncident(TAG_GameCheckShip_Fire, TAG_GameCheckShip_Hold));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckShipWorldSave, "GameCheck.ShipWorld.Save", GameTest::Flags)
bool FGameCheckShipWorldSave::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UIncidentManager* Incidents = Test.Begin(*this) ? Test.Game<UIncidentManager>() : nullptr;
	if (!Incidents)
	{
		return false;
	}
	UIncidentDefinition* Fire = Objects.Make<UIncidentDefinition>();
	Fire->IncidentTag = TAG_GameCheckShip_Fire;
	Fire->bTriggersAlarm = false;
	FIncidentEscalationStage& Stage = Fire->Escalation.AddDefaulted_GetRef();
	Stage.AfterSeconds = 600.f;
	Stage.Severity = EShipIncidentSeverity::Critical;

	const FGuid Id = Incidents->TriggerIncidentFromDefinition(Fire, TAG_GameCheckShip_Deck);
	Test.PassTime(400.0);
	const FInstancedStruct Saved = ISaveable::Execute_CaptureState(Incidents);

	Incidents->ResolveAllIncidents();
	Incidents->CutPower(TAG_GameCheckShip_Hold);
	ISaveable::Execute_RestoreState(Incidents, Saved);
	TestTrue(TEXT("The saved problem is back"), Incidents->HasActiveIncident(TAG_GameCheckShip_Fire, TAG_GameCheckShip_Deck));
	TestFalse(TEXT("What came after the save is gone"), Incidents->IsPowerCut(TAG_GameCheckShip_Hold));

	// It had waited 400 s of its 600: 200 are left, not 600.
	Test.PassTime(250.0);
	FShipIncident Now;
	TestTrue(TEXT("It gets worse at the time it would have"), Incidents->GetIncident(Id, Now) && Now.Severity == EShipIncidentSeverity::Critical);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
