#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "RepairRecipe.h"
#include "RepairPointComponent.generated.h"

class UAudioComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRepairProgress, bool, bRepairing, float, Progress01);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRepairBrokenChanged, bool, bBroken);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRepairHeldChanged, bool, bHeld);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRepaired, AActor*, Worker);

/** How far the work on a repair point went. */
USTRUCT(BlueprintType)
struct REPAIRPOINTS_API FRepairWorkState
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	float Progress01 = 0.f;

	UPROPERTY(SaveGame)
	bool bPartsPaid = false;

	/** Seconds before a held point slips back (0 = not held). */
	UPROPERTY(SaveGame)
	float HoldLeft = 0.f;

	/** For a point that starts broken: still not repaired. */
	UPROPERTY(SaveGame)
	bool bStartNeeded = false;
};

/**
 * A thing to repair on site: an invisible box the player uses. Interact once to start working,
 * again to stop. The work takes RepairSeconds, makes a noise the AI hears, pauses when the worker
 * walks away and keeps its progress. So the player can stop, deal with what comes, and go on.
 *
 * It only offers the repair while something needs it: SetNeeded(Source, true), called by bridges
 * (a ship incident, a mission objective) or by the game, or bStartsBroken. Several sources can need
 * the same repair; doing it once answers them all.
 *
 * A recipe (Project Settings > Repair Points, found by Repair Tag) can set how the work goes:
 * - Parts: used up when the work ends. Without them the thing can be patched up: longer, and
 *   Event.Repair.Makeshift tells whoever cares that it will not last.
 * - Hold group: several points that only count once they all hold at the same time.
 *
 * Place and size the box over the thing (cabinet, valve, relay). Sparks, lights and animation are
 * the actor's job: listen to OnBrokenChanged and OnRepairProgress. ARepairPoint is a ready-made actor.
 */
UCLASS(ClassGroup = (Repair), meta = (BlueprintSpawnableComponent))
class REPAIRPOINTS_API URepairPointComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	URepairPointComponent();

	// ---- What it is ----

	/** Name of this repair, sent with Event.Repair.* (Objective.SubstationB.Relay...). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	FGameplayTag RepairTag;

	/** Kind of problem it fixes (Incident.Power...), for bridges. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	FGameplayTag ProblemTag;

	/** Zone it serves, for bridges. Empty = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	FGameplayTag Zone;

	/** How the repair goes. Empty = the recipe of Project Settings > Repair Points with this Repair Tag,
	 *  else the values below. A recipe replaces them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	TObjectPtr<URepairRecipe> Recipe;

	/** Broken from the start, without waiting for a bridge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	bool bStartsBroken = false;

	/** Prompt while broken ("Rearm the relay"). Empty = game text Repair.Prompt.Start. The progress is added. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	FText RepairPrompt;

	// ---- The work ----

	/** Seconds of work, hands on it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Work", meta = (ClampMin = "0.1", Units = "s"))
	float RepairSeconds = 20.f;

	/** The worker must stay this close, in cm, or the work pauses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Work", meta = (ClampMin = "50.0", Units = "cm"))
	float Reach = 250.f;

	/** Progress lost per second while nobody works on it (0 = kept for ever). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Work", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressLossPerSecond = 0.f;

	/** How loud the work is for the AI (0 = silent), every NoiseInterval seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Noise", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Noise", meta = (ClampMin = "0.2", Units = "s"))
	float NoiseInterval = 2.f;

	/** See URepairRecipe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Parts", meta = (TitleProperty = "Name"))
	TArray<FRepairPart> Parts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Parts")
	bool bMakeshiftAllowed = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Parts", meta = (ClampMin = "1.0"))
	float MakeshiftTimeFactor = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Hold")
	FGameplayTag HoldGroup;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Hold", meta = (ClampMin = "0.0", Units = "s"))
	float HoldSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Sound")
	TObjectPtr<USoundBase> WorkLoopSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair|Sound")
	TObjectPtr<USoundBase> DoneSound;

	// ---- State ----

	/** Source (a bridge, a script) needs this repair, or no longer does. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	void SetNeeded(FName Source, bool bNeeded);

	UFUNCTION(BlueprintPure, Category = "Repair")
	bool IsBroken() const { return NeededBy.Num() > 0; }

	UFUNCTION(BlueprintPure, Category = "Repair")
	bool IsRepairing() const { return Worker.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Repair")
	float GetProgress01() const { return Progress01; }

	/** Its own work is done and it waits for the rest of its hold group. */
	UFUNCTION(BlueprintPure, Category = "Repair")
	bool IsHeld() const { return HoldLeft > 0.f; }

	/** Seconds before a held point slips back. */
	UFUNCTION(BlueprintPure, Category = "Repair")
	float GetHoldLeft() const { return HoldLeft; }

	/** The parts were already used (a held point that slipped back does not ask for them again). */
	UFUNCTION(BlueprintPure, Category = "Repair")
	bool ArePartsPaid() const { return bPartsPaid; }

	/** Starts working (what Interact does). False if there is nothing to repair, or no parts for it. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	bool StartRepair(AActor* InWorker);

	/** Stops working. The progress is kept. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	void StopRepair();

	/** Repaired now, whatever the progress (a script, a test). InWorker may be null. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	void FinishRepair(AActor* InWorker);

	/** For a save system. */
	FRepairWorkState GetWorkState() const;

	/** A point that starts broken but was already repaired in this game: repaired again, silently. */
	void RestoreStartNeeded(bool bNeeded);

	/** Puts the work back where it was. Only counts once the point is broken: whoever needs it speaks first. */
	void RestoreWork(const FRepairWorkState& State);

	UPROPERTY(BlueprintAssignable, Category = "Repair")
	FOnRepairBrokenChanged OnBrokenChanged;

	/** It holds (waiting for its group), or no longer. */
	UPROPERTY(BlueprintAssignable, Category = "Repair")
	FOnRepairHeldChanged OnHeldChanged;

	/** Work started, went on (each tick) or stopped. */
	UPROPERTY(BlueprintAssignable, Category = "Repair")
	FOnRepairProgress OnRepairProgress;

	UPROPERTY(BlueprintAssignable, Category = "Repair")
	FOnRepaired OnRepaired;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Publish(const FGameplayTag& EventTag, AActor* InWorker) const;
	void StopLoop();
	void ApplyRecipe();

	/** Repaired for good: tells everyone. */
	void CompleteRepair(AActor* InWorker);
	/** True if every other broken point of the hold group holds. */
	bool IsGroupHolding(TArray<URepairPointComponent*>& OutOthers) const;
	void SetHoldLeft(float Seconds);
	/** Parts still to use: none once paid. */
	bool WorkerHasParts(const AActor* InWorker) const;

	TSet<FName> NeededBy;
	TWeakObjectPtr<AActor> Worker;

	/** The worker had a controller when the work began: without one since, it is a body left behind.
	 *  A machine driven from a distance may never have one. */
	bool bWorkerWasControlled = false;
	float Progress01 = 0.f;
	float NoiseCountdown = 0.f;
	float HoldLeft = 0.f;
	/** This work goes on without the parts. */
	bool bMakeshift = false;
	bool bPartsPaid = false;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> LoopAudio;
};
