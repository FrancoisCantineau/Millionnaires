#include "HydroponicsSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace HydroponicsDebug
{
	static void Print(const FString& Text)
	{
		UE_LOG(LogHydroponics, Display, TEXT("%s"), *Text);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.f, FColor::Green, Text);
		}
	}

	/** The farm named by the last argument that is a tag, else the first farm. */
	static FGameplayTag FarmOf(const UHydroponicsSubsystem& Farms, const TArray<FString>& Args)
	{
		for (const FString& Arg : Args)
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Arg), false);
			if (Tag.IsValid())
			{
				return Tag;
			}
		}
		const TArray<FGameplayTag> Zones = Farms.GetFarmZones();
		return Zones.Num() > 0 ? Zones[0] : FGameplayTag();
	}

	static void List(const UHydroponicsSubsystem& Farms)
	{
		for (const FGameplayTag& Zone : Farms.GetFarmZones())
		{
			FHydroFarmReport R;
			Farms.GetReport(Zone, R);
			Print(FString::Printf(TEXT("%s  %s  power %d  mains %d  water %.2f  nutrients %.2f  infested %.2f  speed %.2f  growing %d  ripe %d (%.1f units)  dead %d  next in %.1f h"),
				*Zone.ToString(), R.bRunning ? TEXT("running") : TEXT("stopped"), R.bPowered ? 1 : 0, R.bWaterSupply ? 1 : 0, R.Water01, R.Nutrients01,
				R.Infestation01, R.Speed01, R.Growing, R.Ripe, R.RipeUnits, R.Dead, R.HoursToRipe));
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GHydroListCmd(
	TEXT("hydro.list"), TEXT("hydro.list: every farm and its state."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(World))
		{
			HydroponicsDebug::List(*Farms);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHydroStartCmd(
	TEXT("hydro.start"), TEXT("hydro.start [zone]: restarts a farm."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(World))
		{
			Farms->StartFarm(HydroponicsDebug::FarmOf(*Farms, Args));
			HydroponicsDebug::List(*Farms);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHydroAdvanceCmd(
	TEXT("hydro.advance"), TEXT("hydro.advance <hours>: lets the farms alone live that long."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(World))
		{
			Farms->Simulate(Args.Num() > 0 ? FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 1000.f) : 6.f);
			HydroponicsDebug::List(*Farms);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHydroFeedCmd(
	TEXT("hydro.feed"), TEXT("hydro.feed <compost units> [zone]: nutrients."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(World))
		{
			Farms->Tend(HydroponicsDebug::FarmOf(*Farms, Args), Args.Num() > 0 ? FCString::Atof(*Args[0]) : 5.f);
			HydroponicsDebug::List(*Farms);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHydroCropCmd(
	TEXT("hydro.crop"), TEXT("hydro.crop <crop id> [zone]: what is planted next."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(World))
		{
			const bool bDone = Args.Num() > 0 && Farms->SetNextCrop(HydroponicsDebug::FarmOf(*Farms, Args), FName(*Args[0]));
			HydroponicsDebug::Print(bDone ? TEXT("Next crop set.") : TEXT("Usage: hydro.crop <crop id> [zone]"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHydroRipenCmd(
	TEXT("hydro.ripen"), TEXT("hydro.ripen [zone]: every bed ripe now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UHydroponicsSubsystem* Farms = UHydroponicsSubsystem::Get(World))
		{
			Farms->RipenAll(HydroponicsDebug::FarmOf(*Farms, Args));
			HydroponicsDebug::List(*Farms);
		}
	}));
