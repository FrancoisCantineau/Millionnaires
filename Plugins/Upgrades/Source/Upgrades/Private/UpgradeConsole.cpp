#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameplayTagContainer.h"
#include "HAL/IConsoleManager.h"
#include "UpgradeSubsystem.h"
#include "UpgradesLog.h"

namespace UpgradeConsolePrivate
{
	UUpgradeSubsystem* GetUpgrades(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UUpgradeSubsystem>() : nullptr;
	}

	FGameplayTag ParseTag(const TArray<FString>& Args)
	{
		return Args.Num() > 0 ? FGameplayTag::RequestGameplayTag(FName(*Args[0]), false) : FGameplayTag();
	}
}

static FAutoConsoleCommandWithWorldAndArgs GUpgradeListCommand(
	TEXT("upgrade.list"),
	TEXT("Lists every upgrade (rank / max, schematic, job in progress) and every recipe."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UUpgradeSubsystem* Upgrades = UpgradeConsolePrivate::GetUpgrades(World);
		if (!Upgrades)
		{
			return;
		}
		for (const UUpgradeDefinition* Upgrade : Upgrades->GetUpgrades())
		{
			if (Upgrade)
			{
				UE_LOG(LogUpgrades, Display, TEXT("%s  %d/%d%s%s"), *Upgrade->UpgradeId.ToString(), Upgrades->GetRank(Upgrade->UpgradeId),
					Upgrade->GetMaxRank(), Upgrades->IsSchematicKnown(Upgrade->Schematic) ? TEXT("") : TEXT("  (plan missing)"),
					Upgrades->IsBeingInstalled(Upgrade->UpgradeId) ? TEXT("  (being installed)") : TEXT(""));
			}
		}
		for (const UCraftRecipe* Recipe : Upgrades->GetRecipes())
		{
			if (Recipe)
			{
				UE_LOG(LogUpgrades, Display, TEXT("%s%s"), *Recipe->RecipeId.ToString(),
					Upgrades->IsSchematicKnown(Recipe->Schematic) ? TEXT("") : TEXT("  (plan missing)"));
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GUpgradeGiveCommand(
	TEXT("upgrade.give"),
	TEXT("upgrade.give <Upgrade.Id> [rank]: installs a rank without paying (default: max). Rank 0 removes it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UUpgradeSubsystem* Upgrades = UpgradeConsolePrivate::GetUpgrades(World);
		const FGameplayTag Id = UpgradeConsolePrivate::ParseTag(Args);
		const UUpgradeDefinition* Upgrade = Upgrades ? Upgrades->FindUpgrade(Id) : nullptr;
		if (!Upgrade)
		{
			UE_LOG(LogUpgrades, Warning, TEXT("upgrade.give: unknown upgrade (see upgrade.list)."));
			return;
		}
		const int32 Rank = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : Upgrade->GetMaxRank();
		Upgrades->SetRank(Id, FMath::Clamp(Rank, 0, Upgrade->GetMaxRank()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GUpgradeLearnCommand(
	TEXT("upgrade.learn"),
	TEXT("upgrade.learn <Schematic.Tag>: learns a schematic (plan)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UUpgradeSubsystem* Upgrades = UpgradeConsolePrivate::GetUpgrades(World))
		{
			Upgrades->LearnSchematic(UpgradeConsolePrivate::ParseTag(Args));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GUpgradeFinishCommand(
	TEXT("upgrade.finish"),
	TEXT("Finishes every upgrade being installed now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UUpgradeSubsystem* Upgrades = UpgradeConsolePrivate::GetUpgrades(World))
		{
			Upgrades->FinishAllJobs();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GUpgradeResetCommand(
	TEXT("upgrade.reset"),
	TEXT("Forgets every upgrade, job and schematic."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UUpgradeSubsystem* Upgrades = UpgradeConsolePrivate::GetUpgrades(World))
		{
			Upgrades->ResetAll();
		}
	}));
