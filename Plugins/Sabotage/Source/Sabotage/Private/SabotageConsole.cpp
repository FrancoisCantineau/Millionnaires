#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SabotageCase.h"
#include "SabotageLog.h"
#include "SabotageSettings.h"
#include "SabotageSubsystem.h"

namespace SabotageConsolePrivate
{
	static USabotageSubsystem* Get(UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<USabotageSubsystem>() : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GSabotageStatusCommand(
	TEXT("sabotage.status"),
	TEXT("Prints the investigation: board, current act, next act, culprit (spoiler)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const USabotageSubsystem* Sabotage = SabotageConsolePrivate::Get(World);
		if (!Sabotage)
		{
			return;
		}
		const FSabotageAct Act = Sabotage->GetCurrentAct();
		UE_LOG(LogSabotage, Display, TEXT("Case %s, active=%d solved=%d lost=%d, acts=%d, culprit=%s, remaining suspects=%d"),
			*GetNameSafe(Sabotage->GetCase()), Sabotage->IsCaseActive() ? 1 : 0, Sabotage->IsSolved() ? 1 : 0, Sabotage->IsLost() ? 1 : 0,
			Sabotage->GetActsDone(), *Sabotage->DebugGetCulprit().ToString(), Sabotage->CountRemainingSuspects());
		UE_LOG(LogSabotage, Display, TEXT("Current act %d: %s at %s (%s), phase %d, commit at %.0f. Next act at %.0f."),
			Act.Index, *Act.ActTag.ToString(), *Act.SiteId.ToString(), *Act.Zone.ToString(), static_cast<int32>(Act.Phase), Act.CommitTime, Sabotage->GetNextActTime());
		UE_LOG(LogSabotage, Display, TEXT("\n%s"), *Sabotage->BuildBoardText().ToString());
	}));

static FAutoConsoleCommandWithWorldAndArgs GSabotageStartCommand(
	TEXT("sabotage.start"),
	TEXT("sabotage.start [CulpritId]: restarts the Default Case of Project Settings > Sabotage."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		USabotageSubsystem* Sabotage = SabotageConsolePrivate::Get(World);
		USabotageCase* Case = GetDefault<USabotageSettings>()->DefaultCase.LoadSynchronous();
		if (Sabotage && Case)
		{
			Sabotage->StartCase(Case, Args.Num() > 0 ? FName(*Args[0]) : NAME_None);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GSabotageActCommand(
	TEXT("sabotage.act"),
	TEXT("Starts preparing the next act now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (USabotageSubsystem* Sabotage = SabotageConsolePrivate::Get(World))
		{
			Sabotage->ForceNextAct();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GSabotageHintCommand(
	TEXT("sabotage.hint"),
	TEXT("Reveals one more trait of the culprit."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (USabotageSubsystem* Sabotage = SabotageConsolePrivate::Get(World))
		{
			Sabotage->RevealHint(ESabotageFactSource::Other);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GSabotageAccuseCommand(
	TEXT("sabotage.accuse"),
	TEXT("sabotage.accuse SuspectId: accuses a suspect."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		USabotageSubsystem* Sabotage = SabotageConsolePrivate::Get(World);
		if (Sabotage && Args.Num() > 0)
		{
			const bool bRight = Sabotage->Accuse(FName(*Args[0]), nullptr);
			UE_LOG(LogSabotage, Display, TEXT("Accused %s: %s"), *Args[0], bRight ? TEXT("culprit") : TEXT("wrong or not possible"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GSabotageStopCommand(
	TEXT("sabotage.stop"),
	TEXT("Stops and forgets the investigation (it starts again by itself when a site or board loads)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (USabotageSubsystem* Sabotage = SabotageConsolePrivate::Get(World))
		{
			Sabotage->StopCase();
		}
	}));
