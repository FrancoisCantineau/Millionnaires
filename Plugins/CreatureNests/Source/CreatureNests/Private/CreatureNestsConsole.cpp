#include "CreatureNestDefinition.h"
#include "CreatureNestSubsystem.h"
#include "CreatureNestsLog.h"
#include "CreatureNestsTags.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace CreatureNestsConsolePrivate
{
	UCreatureNestSubsystem* GetNests(UWorld* World)
	{
		return World ? UCreatureNestSubsystem::Get(World) : nullptr;
	}

	FGameplayTag ParseTag(const FString& Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(*Name), /*ErrorIfNotFound*/ false);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsList(
	TEXT("nests.list"),
	TEXT("Lists every nest (zone, stage, growth, health, site) and the pressure per zone."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UCreatureNestSubsystem* Nests = CreatureNestsConsolePrivate::GetNests(World);
		if (!Nests)
		{
			return;
		}
		for (const FCreatureNestState& Nest : Nests->GetNests())
		{
			UE_LOG(LogCreatureNests, Display, TEXT("  %s  %s  %s  growth %.2f  health %.2f  site %s  gen %d%s"),
				Nest.Definition ? *Nest.Definition->GetName() : TEXT("?"), *Nest.Zone.ToString(),
				*StaticEnum<ECreatureNestStage>()->GetNameStringByValue(static_cast<int64>(Nest.Stage)),
				Nest.Growth, Nest.Health01, *Nest.SiteId.ToString(), Nest.Generation, Nest.bKnown ? TEXT("  known") : TEXT(""));
		}
		for (const TPair<FGameplayTag, float>& Pair : Nests->GetInfestedZones())
		{
			UE_LOG(LogCreatureNests, Display, TEXT("  zone %s  pressure %.2f"), *Pair.Key.ToString(), Pair.Value);
		}
		for (const UCreatureNestDefinition* Definition : Nests->GetDefinitions())
		{
			UE_LOG(LogCreatureNests, Display, TEXT("  def %s  kind %s"), Definition ? *Definition->GetName() : TEXT("?"), Definition ? *Definition->Kind.ToString() : TEXT(""));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsSeed(
	TEXT("nests.seed"),
	TEXT("nests.seed <zone tag> [definition asset name, default the first one] [growth 0..1, default 0]: lays a nest."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UCreatureNestSubsystem* Nests = CreatureNestsConsolePrivate::GetNests(World);
		if (!Nests || Args.Num() == 0)
		{
			return;
		}
		const FGameplayTag Zone = CreatureNestsConsolePrivate::ParseTag(Args[0]);
		UCreatureNestDefinition* Chosen = nullptr;
		for (UCreatureNestDefinition* Definition : Nests->GetDefinitions())
		{
			if (Definition && (Args.Num() < 2 || Definition->GetName().Equals(Args[1], ESearchCase::IgnoreCase)))
			{
				Chosen = Definition;
				break;
			}
		}
		if (!Zone.IsValid() || !Chosen)
		{
			UE_LOG(LogCreatureNests, Warning, TEXT("nests.seed: unknown zone or definition (see nests.list)."));
			return;
		}
		const float Growth = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.f;
		Nests->SeedNest(Chosen, Zone, Growth, NAME_None, true);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsGrow(
	TEXT("nests.grow"),
	TEXT("nests.grow <game hours>: runs growth and spread forward."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UCreatureNestSubsystem* Nests = CreatureNestsConsolePrivate::GetNests(World))
		{
			Nests->AdvanceHours(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 1.f);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsDamage(
	TEXT("nests.damage"),
	TEXT("nests.damage <zone tag> <amount> [damage kind tag, default Nest.Damage.Fire]: hurts every nest of a zone."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UCreatureNestSubsystem* Nests = CreatureNestsConsolePrivate::GetNests(World);
		if (!Nests || Args.Num() < 2)
		{
			return;
		}
		const FGameplayTag Kind = Args.Num() > 2 ? CreatureNestsConsolePrivate::ParseTag(Args[2]) : CreatureNestsTags::Damage_Fire;
		const int32 Killed = Nests->DamageNestsInZone(CreatureNestsConsolePrivate::ParseTag(Args[0]), FCString::Atof(*Args[1]), Kind);
		UE_LOG(LogCreatureNests, Display, TEXT("nests.damage: %d nest(s) destroyed."), Killed);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsReveal(
	TEXT("nests.reveal"),
	TEXT("nests.reveal [zone tag]: every nest (of a zone) becomes known."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UCreatureNestSubsystem* Nests = CreatureNestsConsolePrivate::GetNests(World))
		{
			Nests->MarkZoneNestsKnown(Args.Num() > 0 ? CreatureNestsConsolePrivate::ParseTag(Args[0]) : FGameplayTag());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsClear(
	TEXT("nests.clear"),
	TEXT("Removes every nest (starting nests come back on the next tick, like a new game)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UCreatureNestSubsystem* Nests = CreatureNestsConsolePrivate::GetNests(World))
		{
			Nests->ResetNests();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCreatureNestsDebug(
	TEXT("nests.debug"),
	TEXT("nests.debug 0/1: on-screen list of the nests."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UCreatureNestSubsystem::bDebugDraw = Args.Num() == 0 ? !UCreatureNestSubsystem::bDebugDraw : FCString::Atoi(*Args[0]) != 0;
	}));
