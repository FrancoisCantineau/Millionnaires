#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "NativeGameplayTags.h"
#include "ProvisionsSettings.h"
#include "ProvisionsSubsystem.h"
#include "ProvisionsTypes.h"
#include "StructUtils/InstancedStruct.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckProvisions_Fresh, "GameCheck.Provisions.Fresh");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckProvisions_Compost, "GameCheck.Provisions.Compost");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckProvisions_ColdRoom, "GameCheck.Provisions.ColdRoom");

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckProvisionsHunger, "GameCheck.Provisions.Hunger", GameTest::Flags)
bool FGameCheckProvisionsHunger::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	UProvisionsSubsystem* Food = Test.Begin(*this) ? Test.Game<UProvisionsSubsystem>() : nullptr;
	if (!Food)
	{
		return false;
	}
	Food->SetCrewHunger(0.f);
	TestTrue(TEXT("Smaller rations, smaller portions"), Food->GetPortion(ERationLevel::Full) > Food->GetPortion(ERationLevel::Reduced)
		&& Food->GetPortion(ERationLevel::Reduced) > Food->GetPortion(ERationLevel::Minimal));
	int32 Days = 0;
	while (Food->GetCrewHungerStage() != ECrewHungerStage::Starving && Days < 30)
	{
		Food->ReportDay(0.f);
		++Days;
	}
	TestTrue(TEXT("Without food the crew starves, not on the first day"), Days > 1 && Days < 30);

	Food->SetRations(ERationLevel::Minimal);
	const FInstancedStruct Saved = ISaveable::Execute_CaptureState(Food);
	const float Hunger = Food->GetCrewHunger01();
	Food->SetRations(ERationLevel::Full);
	for (int32 Day = 0; Day < 10; ++Day)
	{
		Food->ReportDay(1.f);
	}
	TestTrue(TEXT("Fed again, it recovers"), Food->GetCrewHungerStage() == ECrewHungerStage::Fed);
	ISaveable::Execute_RestoreState(Food, Saved);
	TestTrue(TEXT("The save remembers rations and hunger"), Food->GetRations() == ERationLevel::Minimal && FMath::IsNearlyEqual(Food->GetCrewHunger01(), Hunger, 0.001f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckProvisionsCold, "GameCheck.Provisions.Cold", GameTest::Flags)
bool FGameCheckProvisionsCold::RunTest(const FString& Parameters)
{
	FProvisionSpoilRule Rule;
	Rule.Resource = TAG_GameCheckProvisions_Fresh;
	Rule.LossPerDayCold = 0.f;
	Rule.LossPerDayWarm = 0.5f;
	Rule.Becomes = TAG_GameCheckProvisions_Compost;
	Rule.BecomesRatio = 0.5f;
	UProvisionsSettings* Settings = GetMutableDefault<UProvisionsSettings>();
	const TGuardValue<TArray<FProvisionSpoilRule>> Rules(Settings->SpoilRules, TArray<FProvisionSpoilRule>{ Rule });
	const TGuardValue<FGameplayTagContainer> ColdZones(Settings->ColdZones, FGameplayTagContainer(TAG_GameCheckProvisions_ColdRoom));

	FGameTestWorld Test;
	UProvisionsSubsystem* Food = Test.Begin(*this) ? Test.Game<UProvisionsSubsystem>() : nullptr;
	if (!Food)
	{
		return false;
	}
	FGameplayTag Becomes;
	float Units = 0.f;
	TestEqual(TEXT("Nothing is lost in the cold"), Food->GetSpoiled(TAG_GameCheckProvisions_Fresh, 10.f, true, 1.f, Becomes, Units), 0.f);
	TestEqual(TEXT("Half of it in a warm day"), Food->GetSpoiled(TAG_GameCheckProvisions_Fresh, 10.f, false, 1.f, Becomes, Units), 5.f, 0.01f);
	TestTrue(TEXT("It becomes compost"), Becomes == TAG_GameCheckProvisions_Compost && FMath::IsNearlyEqual(Units, 2.5f, 0.01f));

	TestTrue(TEXT("The cold room is cold"), Food->IsCold(TAG_GameCheckProvisions_ColdRoom));
	Food->SetColdPower(TAG_GameCheckProvisions_ColdRoom, TEXT("GameCheck"), false);
	TestFalse(TEXT("Not without current"), Food->IsCold(TAG_GameCheckProvisions_ColdRoom));
	Food->SetColdPower(TAG_GameCheckProvisions_ColdRoom, TEXT("GameCheck"), true);
	TestTrue(TEXT("Cold again with it"), Food->IsCold(TAG_GameCheckProvisions_ColdRoom));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
