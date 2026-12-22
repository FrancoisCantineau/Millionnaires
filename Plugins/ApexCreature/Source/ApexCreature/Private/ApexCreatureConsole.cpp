#include "ApexCreatureDefinition.h"
#include "ApexCreatureLog.h"
#include "ApexCreatureSubsystem.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

static FAutoConsoleCommandWithWorldAndArgs GApexStatus(
	TEXT("apex.status"),
	TEXT("Prints what the apex creature is doing."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(World))
		{
			UE_LOG(LogApexCreature, Display, TEXT("Apex: %s  definition %s  zone %s  player zone %s  appetite %.2f  presence %.2f  satiety %.2f  visits %d  lures %d"),
				*StaticEnum<EApexPhase>()->GetNameStringByValue(static_cast<int64>(Apex->GetPhase())), *GetNameSafe(Apex->GetDefinition()),
				*Apex->GetZone().ToString(), *Apex->GetPlayerZone().ToString(), Apex->GetAppetite(), Apex->GetPresence01(), Apex->GetSatiety(),
				Apex->GetVisitCount(), Apex->GetLures().Num());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GApexWake(
	TEXT("apex.wake"),
	TEXT("apex.wake [zone]: starts a visit now, in that zone or where it likes."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(World))
		{
			const FGameplayTag Zone = Args.Num() > 0 ? FGameplayTag::RequestGameplayTag(FName(*Args[0]), /*ErrorIfNotFound*/ false) : FGameplayTag();
			const bool bDone = Apex->Wake(Zone);
			UE_LOG(LogApexCreature, Display, TEXT("Apex wake: %s (%s)"), bDone ? TEXT("ok") : TEXT("no (already awake, no definition or no open zone)"), *Apex->GetZone().ToString());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GApexNear(
	TEXT("apex.near"),
	TEXT("Brings it to the player's zone: omens start."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(World))
		{
			UE_LOG(LogApexCreature, Display, TEXT("Apex near: %s"), Apex->BringNear() ? TEXT("ok") : TEXT("no (no definition, or the player's zone is unknown)"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GApexShow(
	TEXT("apex.show"),
	TEXT("Skips the omens: it takes its body now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(World))
		{
			UE_LOG(LogApexCreature, Display, TEXT("Apex show: %s"), Apex->ShowNow() ? TEXT("ok") : TEXT("no (no pawn class, no navmesh, or no hidden spot at that distance)"));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GApexLeave(
	TEXT("apex.leave"),
	TEXT("Ends the visit now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(World))
		{
			Apex->EndVisit(EApexOutcome::Bored);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GApexReset(
	TEXT("apex.reset"),
	TEXT("Back to a new game: asleep, grace period running."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(World))
		{
			Apex->ResetApex();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GApexDebug(
	TEXT("apex.debug"),
	TEXT("apex.debug <0|1>: state of the apex creature on screen."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UApexCreatureSubsystem::bDebugDraw = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !UApexCreatureSubsystem::bDebugDraw;
	}));
