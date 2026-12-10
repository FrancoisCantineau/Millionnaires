// Console commands for the game clock.
//   clock.status            prints the day, hour and scale
//   clock.advance 600       jumps 600 game seconds forward (scheduled calls fire on the way)
//   clock.advancehours 2    jumps two in-fiction hours forward
//   clock.scale 10          game seconds per real second

#include "Time/GameClockSubsystem.h"
#include "GameplayCoreLog.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GameClockDebug
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, Message);
		}
		UE_LOG(LogGameplayCore, Log, TEXT("[GameClock] %s"), *Message);
	}

	static void PrintStatus(const UGameClockSubsystem* Clock)
	{
		Print(FString::Printf(TEXT("%s  (%.0f s, scale %.2f%s)"), *Clock->GetDisplayText().ToString(),
			Clock->GetGameTimeSeconds(), Clock->GetTimeScale(), Clock->IsPaused() ? TEXT(", paused") : TEXT("")));
	}
}

static FAutoConsoleCommandWithWorldAndArgs GClockStatusCmd(
	TEXT("clock.status"),
	TEXT("Prints the game clock."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(World))
		{
			GameClockDebug::PrintStatus(Clock);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GClockAdvanceCmd(
	TEXT("clock.advance"),
	TEXT("clock.advance <seconds>: jumps the game clock forward."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGameClockSubsystem* Clock = UGameClockSubsystem::Get(World);
		if (!Clock || Args.Num() < 1)
		{
			GameClockDebug::Print(TEXT("Usage: clock.advance <seconds>"));
			return;
		}
		Clock->AdvanceTime(FCString::Atod(*Args[0]));
		GameClockDebug::PrintStatus(Clock);
	}));

static FAutoConsoleCommandWithWorldAndArgs GClockAdvanceHoursCmd(
	TEXT("clock.advancehours"),
	TEXT("clock.advancehours <hours>: jumps the game clock forward by in-fiction hours."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGameClockSubsystem* Clock = UGameClockSubsystem::Get(World);
		if (!Clock || Args.Num() < 1)
		{
			GameClockDebug::Print(TEXT("Usage: clock.advancehours <hours>"));
			return;
		}
		Clock->AdvanceTime(Clock->HoursToGameSeconds(FCString::Atof(*Args[0])));
		GameClockDebug::PrintStatus(Clock);
	}));

static FAutoConsoleCommandWithWorldAndArgs GClockScaleCmd(
	TEXT("clock.scale"),
	TEXT("clock.scale <x>: game seconds per real second."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGameClockSubsystem* Clock = UGameClockSubsystem::Get(World);
		if (!Clock || Args.Num() < 1)
		{
			GameClockDebug::Print(TEXT("Usage: clock.scale <x>"));
			return;
		}
		Clock->SetTimeScale(FCString::Atof(*Args[0]));
		GameClockDebug::PrintStatus(Clock);
	}));

#endif
