#include "RepairPointsSubsystem.h"

#include "RepairPointComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRepairPoints, Log, All);

URepairPointsSubsystem* URepairPointsSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? World->GetSubsystem<URepairPointsSubsystem>() : nullptr;
}

void URepairPointsSubsystem::RegisterPoint(URepairPointComponent* Point)
{
	if (Point)
	{
		Points.AddUnique(Point);
		OnPointRegistered.Broadcast(Point);
	}
}

void URepairPointsSubsystem::UnregisterPoint(URepairPointComponent* Point)
{
	Points.Remove(Point);
}

TArray<URepairPointComponent*> URepairPointsSubsystem::GetPoints() const
{
	TArray<URepairPointComponent*> Out;
	for (const TWeakObjectPtr<URepairPointComponent>& Point : Points)
	{
		if (Point.IsValid())
		{
			Out.Add(Point.Get());
		}
	}
	return Out;
}

#if !UE_BUILD_SHIPPING

namespace RepairPointsDebug
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Cyan, Message);
		}
		UE_LOG(LogRepairPoints, Log, TEXT("[Repair] %s"), *Message);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GRepairListCmd(
	TEXT("repair.list"),
	TEXT("repair.list: the repair points of the level and their state."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const URepairPointsSubsystem* Subsystem = URepairPointsSubsystem::Get(World);
		const TArray<URepairPointComponent*> Points = Subsystem ? Subsystem->GetPoints() : TArray<URepairPointComponent*>();
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			const URepairPointComponent* Point = Points[Index];
			RepairPointsDebug::Print(FString::Printf(TEXT("%d. %s | %s | problem %s | zone %s | %s (%.0f%%)"), Index + 1,
				*GetNameSafe(Point->GetOwner()), *Point->RepairTag.ToString(), *Point->ProblemTag.ToString(), *Point->Zone.ToString(),
				Point->IsRepairing() ? TEXT("being repaired") : (Point->IsBroken() ? TEXT("BROKEN") : TEXT("ok")), Point->GetProgress01() * 100.f));
		}
		RepairPointsDebug::Print(FString::Printf(TEXT("%d repair point(s)."), Points.Num()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GRepairFinishCmd(
	TEXT("repair.finish"),
	TEXT("repair.finish <number>: finishes a repair at once (numbers of repair.list)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const URepairPointsSubsystem* Subsystem = URepairPointsSubsystem::Get(World);
		const TArray<URepairPointComponent*> Points = Subsystem ? Subsystem->GetPoints() : TArray<URepairPointComponent*>();
		const int32 Index = Args.Num() > 0 ? FCString::Atoi(*Args[0]) - 1 : 0;
		if (!Points.IsValidIndex(Index) || !Points[Index]->IsBroken())
		{
			RepairPointsDebug::Print(TEXT("Nothing to repair there (see repair.list)."));
			return;
		}
		const APlayerController* Controller = World->GetFirstPlayerController();
		Points[Index]->FinishRepair(Controller ? Controller->GetPawn() : nullptr);
		RepairPointsDebug::Print(TEXT("Repaired."));
	}));

#endif
