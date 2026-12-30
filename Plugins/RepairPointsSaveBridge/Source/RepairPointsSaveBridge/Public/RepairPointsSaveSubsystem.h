#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "RepairPointComponent.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "RepairPointsSaveSubsystem.generated.h"

USTRUCT()
struct REPAIRPOINTSSAVEBRIDGE_API FRepairPointsSaveData
{
	GENERATED_BODY()

	/** Each repair point of the actor, by component name. */
	UPROPERTY()
	TMap<FName, FRepairWorkState> Points;
};

/**
 * Saves the repair points placed in the levels (record "RepairPoints"). What is broken is not saved
 * here: the incidents and the missions say it again after a load. So the work is only put back
 * SettleSeconds later, once they have spoken.
 */
UCLASS()
class REPAIRPOINTSSAVEBRIDGE_API URepairPointsSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	URepairPointsSaveSubsystem();

protected:
	virtual bool IsTracked(const AActor& Actor) const override;
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;

private:
	static constexpr float SettleSeconds = 1.f;

	void ApplyWaiting();

	/** Work not put back yet. */
	TMap<TWeakObjectPtr<AActor>, FRepairPointsSaveData> Waiting;
	FTimerHandle SettleTimer;
};
