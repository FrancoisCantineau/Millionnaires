#include "RepairPointsSaveSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

URepairPointsSaveSubsystem::URepairPointsSaveSubsystem()
{
	RecordKey = TEXT("RepairPoints");
	TrackedClass = AActor::StaticClass();
}

bool URepairPointsSaveSubsystem::IsTracked(const AActor& Actor) const
{
	return Actor.FindComponentByClass<URepairPointComponent>() != nullptr;
}

FInstancedStruct URepairPointsSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	if (const FRepairPointsSaveData* NotYet = Waiting.Find(const_cast<AActor*>(&Actor)))
	{
		return FInstancedStruct::Make(*NotYet); // saved within a second of a load
	}
	FRepairPointsSaveData Data;
	TInlineComponentArray<URepairPointComponent*> Points(&Actor);
	for (const URepairPointComponent* Point : Points)
	{
		Data.Points.Add(Point->GetFName(), Point->GetWorkState());
	}
	return FInstancedStruct::Make(Data);
}

void URepairPointsSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	const FRepairPointsSaveData* Data = State.GetPtr<FRepairPointsSaveData>();
	UWorld* World = GetWorld();
	if (!Data || !World)
	{
		return;
	}
	TInlineComponentArray<URepairPointComponent*> Points(&Actor);
	for (URepairPointComponent* Point : Points)
	{
		if (const FRepairWorkState* Work = Data->Points.Find(Point->GetFName()))
		{
			Point->RestoreStartNeeded(Work->bStartNeeded);
		}
	}
	Waiting.Add(&Actor, *Data);
	World->GetTimerManager().SetTimer(SettleTimer, this, &URepairPointsSaveSubsystem::ApplyWaiting, SettleSeconds, false);
}

void URepairPointsSaveSubsystem::ApplyWaiting()
{
	const TMap<TWeakObjectPtr<AActor>, FRepairPointsSaveData> Ready = MoveTemp(Waiting);
	Waiting.Reset();
	for (const TPair<TWeakObjectPtr<AActor>, FRepairPointsSaveData>& Pair : Ready)
	{
		const AActor* Actor = Pair.Key.Get();
		if (!Actor)
		{
			continue;
		}
		TInlineComponentArray<URepairPointComponent*> Points(Actor);
		for (URepairPointComponent* Point : Points)
		{
			const FRepairWorkState* Work = Pair.Value.Points.Find(Point->GetFName());
			if (Work && (Work->Progress01 > 0.f || Work->bPartsPaid || Work->HoldLeft > 0.f))
			{
				Point->RestoreWork(*Work);
			}
		}
	}
}
