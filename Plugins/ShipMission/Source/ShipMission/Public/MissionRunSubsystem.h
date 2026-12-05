#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.generated.h"

UENUM(BlueprintType)
enum class EMissionRunState : uint8
{
	/** No mission. */
	None,
	/** Mission chosen, player still in the start area: the timer waits. */
	Ready,
	/** Timer running, objectives left. */
	Outbound,
	/** Objectives done, timer running: go back to the return area. */
	Returning,
	Succeeded,
	Failed,
	Aborted
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionStateChanged, UMissionDefinition*, Mission, EMissionRunState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionObjectiveCompleted, UMissionDefinition*, Mission, FGameplayTag, ObjectiveTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionCueFired, UMissionDefinition*, Mission, const FMissionCue&, Cue);

/**
 * Runs the current FPS mission: the control room -> objectives -> control room loop.
 *
 * - StartMission(Def): from the dashboard. State Ready, the timer waits until the player leaves the
 *   start area (AMissionAreaVolume with Area.ControlRoom).
 * - Objectives: UMissionObjectiveComponent::CompleteObjective on the repaired object.
 * - Return: entering the return area with every objective done = Succeeded. Timer at 0 = Failed.
 * - Cues (voice lines, power cuts...) are fired through OnMissionCue and Event.Mission.Cue.
 *
 * What a failure costs is decided by the game (listen to OnMissionStateChanged / Event.Mission.Failed).
 * The timer uses world time, so it stops when the game is paused.
 */
UCLASS()
class SHIPMISSION_API UMissionRunSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Starts a mission. Returns false if one is already running (abort it first) or Mission is null. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool StartMission(UMissionDefinition* Mission);

	/** Cancels the running mission (no success, no failure). */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void AbortMission();

	/** Marks an objective of the running mission as done. Ignored if it is not one of its objectives. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void CompleteObjective(FGameplayTag ObjectiveTag);

	/** Called by AMissionAreaVolume when the player enters / leaves an area. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyPlayerEnteredArea(FGameplayTag AreaTag);

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyPlayerLeftArea(FGameplayTag AreaTag);

	/** Adds seconds to the timer (negative removes). Ex: a found battery. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void AddTime(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Mission")
	EMissionRunState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Mission")
	UMissionDefinition* GetActiveMission() const { return ActiveMission; }

	/** True while Ready, Outbound or Returning. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsMissionRunning() const;

	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsTimerRunning() const { return bTimerRunning; }

	/** Seconds left (full time limit while Ready). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	float GetTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsObjectiveCompleted(FGameplayTag ObjectiveTag) const { return CompletedObjectives.HasTagExact(ObjectiveTag); }

	/** True if ObjectiveTag belongs to the running mission and is not done yet. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsObjectivePending(FGameplayTag ObjectiveTag) const;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionStateChanged OnMissionStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionObjectiveCompleted OnObjectiveCompleted;

	/** A cue fired: play its voice, show its subtitle, cut or restore power... */
	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionCueFired OnMissionCue;

	//~ USubsystem
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void SetState(EMissionRunState NewState);
	void StartTimer();
	void TickMission();
	void FinishMission(EMissionRunState FinalState);
	/** Returning + player inside the return area = Succeeded. */
	void TrySucceed();

	/** Fires every cue of this trigger not fired yet. Filter = AreaTag / ObjectiveTag when relevant. */
	void FireCues(EMissionCueTrigger Trigger, FGameplayTag Filter = FGameplayTag());
	void FireCue(int32 CueIndex);

	void Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag = FGameplayTag()) const;

	FGameplayTag GetStartArea() const;
	FGameplayTag GetReturnArea() const;
	double Now() const;

	UPROPERTY()
	TObjectPtr<UMissionDefinition> ActiveMission = nullptr;

	EMissionRunState State = EMissionRunState::None;

	FGameplayTagContainer CompletedObjectives;
	TSet<int32> FiredCues;

	bool bTimerRunning = false;
	bool bWarningSent = false;
	double TimerEndTime = 0.0;
	/** Areas the player is inside right now (volumes can overlap). */
	TMap<FGameplayTag, int32> AreasInside;

	FTimerHandle TickHandle;
};
