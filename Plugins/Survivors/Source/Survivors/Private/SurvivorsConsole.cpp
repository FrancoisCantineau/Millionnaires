#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SurvivorComponent.h"
#include "SurvivorsLog.h"
#include "SurvivorsSubsystem.h"

namespace SurvivorsConsolePrivate
{
	static USurvivorsSubsystem* Get(UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<USurvivorsSubsystem>() : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GSurvivorsListCommand(
	TEXT("survivors.list"),
	TEXT("Lists the loaded survivors: state, trust, current deal, lie chance."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const USurvivorsSubsystem* Survivors = SurvivorsConsolePrivate::Get(World);
		if (!Survivors)
		{
			return;
		}
		const UEnum* StateEnum = StaticEnum<ESurvivorState>();
		for (const USurvivorComponent* Survivor : Survivors->GetLoadedSurvivors())
		{
			FSurvivorDeal Deal;
			const bool bHasDeal = Survivor->GetCurrentDeal(Deal);
			UE_LOG(LogSurvivors, Display, TEXT("%s: %s, trust %.0f, met=%d away=%d, deal=%s, lie chance %.0f%%"),
				*Survivor->SurvivorId.ToString(), *StateEnum->GetNameStringByValue(static_cast<int64>(Survivor->GetState())),
				Survivor->GetTrust(), Survivor->HasMet() ? 1 : 0, Survivor->IsAway() ? 1 : 0,
				bHasDeal ? *Deal.DealId.ToString() : TEXT("none"), Survivor->GetLieChance() * 100.f);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GSurvivorsTrustCommand(
	TEXT("survivors.trust"),
	TEXT("survivors.trust SurvivorId Delta: changes a survivor's trust."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const USurvivorsSubsystem* Survivors = SurvivorsConsolePrivate::Get(World);
		USurvivorComponent* Survivor = (Survivors && Args.Num() > 1) ? Survivors->FindSurvivor(FName(*Args[0])) : nullptr;
		if (Survivor)
		{
			Survivor->AddTrust(FCString::Atof(*Args[1]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GSurvivorsResetCommand(
	TEXT("survivors.reset"),
	TEXT("Forgets every survivor's state (new game)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (USurvivorsSubsystem* Survivors = SurvivorsConsolePrivate::Get(World))
		{
			Survivors->ResetAll();
		}
	}));
