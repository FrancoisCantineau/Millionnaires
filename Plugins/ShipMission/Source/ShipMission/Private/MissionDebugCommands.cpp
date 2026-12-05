// Console commands to test a mission without the dashboard UI.
//   mission.start /Game/Missions/DA_Mission_SubstationB.DA_Mission_SubstationB
//   mission.complete Objective.SubstationB.Relay
//   mission.addtime -400
//   mission.status / mission.abort

#include "MissionRunSubsystem.h"
#include "MissionDefinition.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace ShipMissionDebug
{
	static UMissionRunSubsystem* Get(UWorld* World)
	{
		return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	}

	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, Message);
		}
		UE_LOG(LogTemp, Log, TEXT("[Mission] %s"), *Message);
	}

	static const TCHAR* StateName(EMissionRunState State)
	{
		switch (State)
		{
		case EMissionRunState::Ready: return TEXT("Ready (timer waits)");
		case EMissionRunState::Outbound: return TEXT("Outbound");
		case EMissionRunState::Returning: return TEXT("Returning");
		case EMissionRunState::Succeeded: return TEXT("Succeeded");
		case EMissionRunState::Failed: return TEXT("Failed");
		case EMissionRunState::Aborted: return TEXT("Aborted");
		default: return TEXT("None");
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GMissionStartCmd(
	TEXT("mission.start"),
	TEXT("mission.start <MissionDefinition asset path>: starts a mission."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMissionRunSubsystem* Missions = ShipMissionDebug::Get(World);
		if (!Missions || Args.Num() < 1)
		{
			ShipMissionDebug::Print(TEXT("Usage: mission.start /Game/Path/DA_Mission.DA_Mission"));
			return;
		}
		UMissionDefinition* Mission = LoadObject<UMissionDefinition>(nullptr, *Args[0]);
		if (!Mission)
		{
			ShipMissionDebug::Print(FString::Printf(TEXT("No MissionDefinition at %s"), *Args[0]));
			return;
		}
		ShipMissionDebug::Print(Missions->StartMission(Mission) ? TEXT("Mission started.") : TEXT("Could not start (one already running?)."));
	}));

static FAutoConsoleCommandWithWorldAndArgs GMissionCompleteCmd(
	TEXT("mission.complete"),
	TEXT("mission.complete <ObjectiveTag>: completes an objective of the running mission."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UMissionRunSubsystem* Missions = ShipMissionDebug::Get(World);
		if (!Missions || Args.Num() < 1)
		{
			return;
		}
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Args[0]), false);
		Missions->CompleteObjective(Tag);
		ShipMissionDebug::Print(FString::Printf(TEXT("State: %s"), ShipMissionDebug::StateName(Missions->GetState())));
	}));

static FAutoConsoleCommandWithWorldAndArgs GMissionAddTimeCmd(
	TEXT("mission.addtime"),
	TEXT("mission.addtime <seconds>: adds (or removes, if negative) time to the running mission."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UMissionRunSubsystem* Missions = ShipMissionDebug::Get(World))
		{
			Missions->AddTime(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 60.f);
			ShipMissionDebug::Print(FString::Printf(TEXT("Time left: %.0f s"), Missions->GetTimeRemaining()));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMissionStatusCmd(
	TEXT("mission.status"),
	TEXT("mission.status: state and time left of the running mission."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UMissionRunSubsystem* Missions = ShipMissionDebug::Get(World))
		{
			ShipMissionDebug::Print(FString::Printf(TEXT("%s | %s | %.0f s left"),
				Missions->GetActiveMission() ? *Missions->GetActiveMission()->GetName() : TEXT("no mission"),
				ShipMissionDebug::StateName(Missions->GetState()),
				Missions->GetTimeRemaining()));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMissionAbortCmd(
	TEXT("mission.abort"),
	TEXT("mission.abort: cancels the running mission."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UMissionRunSubsystem* Missions = ShipMissionDebug::Get(World))
		{
			Missions->AbortMission();
		}
	}));

#endif
