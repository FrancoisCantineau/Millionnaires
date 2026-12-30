#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HydroponicsSettings.h"
#include "HydroponicsSubsystem.h"
#include "HydroponicsTypes.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckHydro_Zone, "GameCheck.Hydroponics.Zone");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckHydro_Food, "GameCheck.Hydroponics.Food");

namespace HydroponicsTests
{
	/** One farm of two beds with a crop ripe in ten hours. */
	struct FSettings
	{
		UHydroponicsSettings* Settings = GetMutableDefault<UHydroponicsSettings>();
		TGuardValue<TArray<FHydroCrop>> Crops{ Settings->Crops, MakeCrops() };
		TGuardValue<TArray<FHydroFarmConfig>> Farms{ Settings->Farms, MakeFarms() };
		TGuardValue<float> Spread{ Settings->PlantingSpread01, 0.f };
		TGuardValue<float> Dark{ Settings->DarkDeathHours, 40.f };

		static TArray<FHydroCrop> MakeCrops()
		{
			FHydroCrop Crop;
			Crop.Id = TEXT("GameCheckCrop");
			Crop.Produce = TAG_GameCheckHydro_Food;
			Crop.Yield = 3.f;
			Crop.GrowHours = 10.f;
			Crop.RipeHours = 1000.f;
			return { Crop };
		}

		static TArray<FHydroFarmConfig> MakeFarms()
		{
			FHydroFarmConfig Farm;
			Farm.Zone = TAG_GameCheckHydro_Zone;
			Farm.Beds = 2;
			Farm.StartWater01 = 1.f;
			Farm.StartNutrients01 = 1.f;
			return { Farm };
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckHydroponicsHarvest, "GameCheck.Hydroponics.Harvest", GameTest::Flags)
bool FGameCheckHydroponicsHarvest::RunTest(const FString& Parameters)
{
	const HydroponicsTests::FSettings Settings;
	FGameTestWorld Test;
	UHydroponicsSubsystem* Farms = Test.Begin(*this) ? Test.Game<UHydroponicsSubsystem>() : nullptr;
	if (!Farms)
	{
		return false;
	}
	FHydroFarmReport Report;
	TestTrue(TEXT("Stopped at first"), Farms->GetReport(TAG_GameCheckHydro_Zone, Report) && !Report.bRunning);
	TestTrue(TEXT("It starts"), Farms->StartFarm(TAG_GameCheckHydro_Zone));
	Farms->Simulate(5.f);
	Farms->GetReport(TAG_GameCheckHydro_Zone, Report);
	TestTrue(TEXT("Half way: nothing to pick"), Report.Growing == 2 && Farms->Harvest(TAG_GameCheckHydro_Zone, 0, nullptr) == 0);
	Farms->Simulate(8.f);
	Farms->GetReport(TAG_GameCheckHydro_Zone, Report);
	TestEqual(TEXT("Both beds are ripe"), Report.Ripe, 2);
	TestEqual(TEXT("Three units picked"), Farms->Harvest(TAG_GameCheckHydro_Zone, 0, nullptr), 3);
	Farms->GetReport(TAG_GameCheckHydro_Zone, Report);
	TestTrue(TEXT("The bed grows again"), Report.Ripe == 1 && Report.Growing == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckHydroponicsDark, "GameCheck.Hydroponics.Dark", GameTest::Flags)
bool FGameCheckHydroponicsDark::RunTest(const FString& Parameters)
{
	const HydroponicsTests::FSettings Settings;
	FGameTestWorld Test;
	UHydroponicsSubsystem* Farms = Test.Begin(*this) ? Test.Game<UHydroponicsSubsystem>() : nullptr;
	if (!Farms)
	{
		return false;
	}
	Farms->StartFarm(TAG_GameCheckHydro_Zone);
	Farms->Simulate(2.f);
	const FInstancedStruct Saved = ISaveable::Execute_CaptureState(Farms);

	Farms->SetPower(TAG_GameCheckHydro_Zone, TEXT("GameCheck"), false);
	TestTrue(TEXT("No light: trouble"), Farms->HasTrouble(TAG_GameCheckHydro_Zone, EHydroTrouble::Light));
	Farms->Simulate(12.f);
	FHydroFarmReport Report;
	Farms->GetReport(TAG_GameCheckHydro_Zone, Report);
	TestEqual(TEXT("Nothing ripens in the dark"), Report.Ripe, 0);
	Farms->Simulate(40.f);
	Farms->GetReport(TAG_GameCheckHydro_Zone, Report);
	TestEqual(TEXT("Everything dies in the end"), Report.Dead, 2);

	Farms->SetPower(TAG_GameCheckHydro_Zone, TEXT("GameCheck"), true);
	TestTrue(TEXT("A dead bed is cleared and planted"), Farms->ClearBed(TAG_GameCheckHydro_Zone, 0, nullptr));
	ISaveable::Execute_RestoreState(Farms, Saved);
	Farms->GetReport(TAG_GameCheckHydro_Zone, Report);
	TestTrue(TEXT("The save brings both beds back"), Report.bRunning && Report.Growing == 2 && Report.Dead == 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
