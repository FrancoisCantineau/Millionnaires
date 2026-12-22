// Console commands to test the growth without waiting for the clock.
//   growth.list                              areas, level, stage, hearts, speed
//   growth.set <Area> <Level 0..1>           sets an area's level
//   growth.seed <Area> [Amount]              adds growth (default 0.1)
//   growth.scorch <Area> [Amount] [Hours]    burns an area back (default 0.3, settings' hours)
//   growth.advance <Hours>                   runs the growth that many game hours at once
//   growth.heart.kill <HeartId>              kills a heart
//   growth.reset                             new game state (settings)

#include "OrganicGrowthModule.h"
#include "OrganicGrowthSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace OrganicGrowthDebug
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor(150, 220, 90), Message);
		}
		UE_LOG(LogOrganicGrowth, Log, TEXT("[Growth] %s"), *Message);
	}

	static UOrganicGrowthSubsystem* GetGrowth(UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = UOrganicGrowthSubsystem::Get(World);
		if (!Growth)
		{
			Print(TEXT("No growth subsystem (start the game first)."));
		}
		return Growth;
	}

	static bool ParseArea(const TArray<FString>& Args, int32 Index, FGameplayTag& OutArea)
	{
		if (!Args.IsValidIndex(Index))
		{
			return false;
		}
		OutArea = FGameplayTag::RequestGameplayTag(FName(*Args[Index]), false);
		if (!OutArea.IsValid())
		{
			Print(FString::Printf(TEXT("Unknown tag %s"), *Args[Index]));
		}
		return OutArea.IsValid();
	}

	static float ParseFloat(const TArray<FString>& Args, int32 Index, float Default)
	{
		return Args.IsValidIndex(Index) ? FCString::Atof(*Args[Index]) : Default;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GGrowthListCmd(
	TEXT("growth.list"),
	TEXT("growth.list: every growth area, its level, stage, hearts and speed."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World);
		if (!Growth)
		{
			return;
		}
		const TArray<FGrowthAreaState> States = Growth->GetAreaStates();
		if (States.Num() == 0)
		{
			OrganicGrowthDebug::Print(TEXT("No growth area (Project Settings > Organic Growth > Areas)."));
		}
		for (const FGrowthAreaState& State : States)
		{
			OrganicGrowthDebug::Print(FString::Printf(TEXT("%s  %.2f  %s  hearts %d  %+.3f/h%s"),
				*State.Area.ToString(), State.Level, *UEnum::GetDisplayValueAsText(State.Stage).ToString(),
				State.LivingHearts, State.LevelPerHour,
				State.ScorchedSecondsLeft > 0.0 ? *FString::Printf(TEXT("  scorched %.0fs"), State.ScorchedSecondsLeft) : TEXT("")));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GGrowthSetCmd(
	TEXT("growth.set"),
	TEXT("growth.set <Area tag> <Level 0..1>: sets an area's growth level."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World);
		FGameplayTag Area;
		if (!Growth || Args.Num() < 2 || !OrganicGrowthDebug::ParseArea(Args, 0, Area))
		{
			OrganicGrowthDebug::Print(TEXT("Usage: growth.set <Area tag> <Level 0..1>"));
			return;
		}
		Growth->SetLevel(Area, OrganicGrowthDebug::ParseFloat(Args, 1, 0.f));
		OrganicGrowthDebug::Print(FString::Printf(TEXT("%s: %.2f (%s)"), *Area.ToString(), Growth->GetLevel(Area),
			*UEnum::GetDisplayValueAsText(Growth->GetStage(Area)).ToString()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGrowthSeedCmd(
	TEXT("growth.seed"),
	TEXT("growth.seed <Area tag> [Amount]: adds growth to an area (default 0.1)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World);
		FGameplayTag Area;
		if (!Growth || !OrganicGrowthDebug::ParseArea(Args, 0, Area))
		{
			OrganicGrowthDebug::Print(TEXT("Usage: growth.seed <Area tag> [Amount]"));
			return;
		}
		Growth->Seed(Area, OrganicGrowthDebug::ParseFloat(Args, 1, 0.1f));
		OrganicGrowthDebug::Print(FString::Printf(TEXT("%s: %.2f"), *Area.ToString(), Growth->GetLevel(Area)));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGrowthScorchCmd(
	TEXT("growth.scorch"),
	TEXT("growth.scorch <Area tag> [Amount] [Hours]: burns an area back (default 0.3, Project Settings' hours)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World);
		FGameplayTag Area;
		if (!Growth || !OrganicGrowthDebug::ParseArea(Args, 0, Area))
		{
			OrganicGrowthDebug::Print(TEXT("Usage: growth.scorch <Area tag> [Amount] [Hours]"));
			return;
		}
		Growth->Scorch(Area, OrganicGrowthDebug::ParseFloat(Args, 1, 0.3f), OrganicGrowthDebug::ParseFloat(Args, 2, -1.f));
		OrganicGrowthDebug::Print(FString::Printf(TEXT("%s scorched: %.2f"), *Area.ToString(), Growth->GetLevel(Area)));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGrowthAdvanceCmd(
	TEXT("growth.advance"),
	TEXT("growth.advance <Hours>: runs the growth that many game hours at once (the clock does not move)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World);
		if (!Growth || Args.Num() < 1)
		{
			OrganicGrowthDebug::Print(TEXT("Usage: growth.advance <Hours>"));
			return;
		}
		const float Hours = FMath::Clamp(OrganicGrowthDebug::ParseFloat(Args, 0, 1.f), 0.f, 240.f);
		Growth->Simulate(Hours);
		OrganicGrowthDebug::Print(FString::Printf(TEXT("Growth advanced %.1f game hours (growth.list to see)."), Hours));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGrowthHeartKillCmd(
	TEXT("growth.heart.kill"),
	TEXT("growth.heart.kill <HeartId>: kills a heart (placed hearts stay visible until the level reloads)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World);
		if (!Growth || Args.Num() < 1)
		{
			OrganicGrowthDebug::Print(TEXT("Usage: growth.heart.kill <HeartId>"));
			return;
		}
		const bool bKilled = Growth->DestroyHeart(FName(*Args[0]));
		OrganicGrowthDebug::Print(FString::Printf(TEXT("Heart %s: %s"), *Args[0], bKilled ? TEXT("killed") : TEXT("unknown or already dead")));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGrowthResetCmd(
	TEXT("growth.reset"),
	TEXT("growth.reset: every area back to its start level, hearts alive, nothing cleared."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOrganicGrowthSubsystem* Growth = OrganicGrowthDebug::GetGrowth(World))
		{
			Growth->ResetGrowth();
			OrganicGrowthDebug::Print(TEXT("Growth reset."));
		}
	}));

#endif
