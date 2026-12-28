#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "RepairPointComponent.generated.h"

class UAudioComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRepairProgress, bool, bRepairing, float, Progress01);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRepairBrokenChanged, bool, bBroken);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRepaired, AActor*, Worker);

/**
 * A thing to repair on site: an invisible box the player uses. Interact once to start working,
 * again to stop. The work takes RepairSeconds, makes a noise the AI hears, pauses when the worker
 * walks away and keeps its progress. So the player can stop, deal with what comes, and go on.
 *
 * It only offers the repair while something needs it: SetNeeded(Source, true), called by bridges
 * (a ship incident, a mission objective) or by the game, or bStartsBroken. Several sources can need
 * the same repair; doing it once answers them all.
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

	/** Starts working (what Interact does). False if there is nothing to repair. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	bool StartRepair(AActor* InWorker);

	/** Stops working. The progress is kept. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	void StopRepair();

	/** Repaired now, whatever the progress (a script, a test). InWorker may be null. */
	UFUNCTION(BlueprintCallable, Category = "Repair")
	void FinishRepair(AActor* InWorker);

	UPROPERTY(BlueprintAssignable, Category = "Repair")
	FOnRepairBrokenChanged OnBrokenChanged;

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

	TSet<FName> NeededBy;
	TWeakObjectPtr<AActor> Worker;
	float Progress01 = 0.f;
	float NoiseCountdown = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> LoopAudio;
};
