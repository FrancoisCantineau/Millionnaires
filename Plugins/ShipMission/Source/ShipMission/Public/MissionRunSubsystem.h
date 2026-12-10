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
	/** The problem is on the dashboard, the player is still in the start area. The ship clock already runs. */
	Ready,
	/** Player out, objectives left. */
	Outbound,
	/** Objectives done: go back to the return area. */
	Returning,
	Succeeded,
	/** Declared by the game (FailMission): zone lost, crew member dead... Never by a countdown. */
	Failed,
	Aborted
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionStateChanged, UMissionDefinition*, Mission, EMissionRunState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionObjectiveCompleted, UMissionDefinition*, Mission, FGameplayTag, ObjectiveTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionCueFired, UMissionDefinition*, Mission, const FMissionCue&, Cue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionPressureChanged, UMissionDefinition*, Mission, int32, PressureLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMissionOffersChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnMissionObjectiveProgress, UMissionDefinition*, Mission, FGameplayTag, ObjectiveTag, int32, Current, int32, Target);

/**
 * Runs the current FPS mission: control room -> objectives -> control room. No countdown, no game over:
 * the ship clock starts when the problem appears (StartMission, called by the dashboard / incident
 * logic, not when the player decides to go) and never stops, even in the control room. AtElapsed cues
 * are escalation steps; each one that bRaisesPressure raises the pressure level.
 *
 * - Objectives: UMissionObjectiveComponent::CompleteObjective on the repaired object.
 * - Return: entering the return area with every objective done = Succeeded.
 * - Failure only if the game calls FailMission (what it costs is the game's rule).
 * - Cues (voice lines, power cuts...) are fired through OnMissionCue and Event.Mission.Cue.
 *
 * - Offers: problems waiting on the dashboard (OfferMission). The player picks one, StartMission takes it.
 * - Event objectives (UMissionDefinition::EventObjectives) count events of the gameplay event bus.
 * - Success publishes Event.Mission.Reward (money in Magnitude, reward tags) and asks the shortcuts
 *   plugin to open UnlockShortcuts (Event.Shortcut.UnlockRequested).
 *
 * The clock is the ship clock (UGameClockSubsystem): it stops when the game is paused and AdvanceClock
 * moves the whole ship forward (incidents escalate too).
 */
UCLASS()
class SHIPMISSION_API UMissionRunSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The problem appears: the clock starts now. Returns false if one is already running or Mission is null. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool StartMission(UMissionDefinition* Mission);

	/** Cancels the running mission (no success, no failure). */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void AbortMission();

	/** The game decides the mission is lost (zone lost, crew member dead...). */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void FailMission();

	/** Marks an objective of the running mission as done. Ignored if it is not one of its objectives. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void CompleteObjective(FGameplayTag ObjectiveTag);

	/** Called by AMissionAreaVolume when the player enters / leaves an area. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyPlayerEnteredArea(FGameplayTag AreaTag);

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyPlayerLeftArea(FGameplayTag AreaTag);

	// ---- Offers (the dashboard) ----

	/** Puts a mission on the dashboard. False if already offered or running. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Offers")
	bool OfferMission(UMissionDefinition* Mission);

	/** Takes it off the dashboard (the problem was fixed another way...). */
	UFUNCTION(BlueprintCallable, Category = "Mission|Offers")
	bool WithdrawOffer(UMissionDefinition* Mission);

	UFUNCTION(BlueprintPure, Category = "Mission|Offers")
	TArray<UMissionDefinition*> GetOfferedMissions() const;

	UFUNCTION(BlueprintPure, Category = "Mission|Offers")
	bool IsMissionOffered(const UMissionDefinition* Mission) const;

	UPROPERTY(BlueprintAssignable, Category = "Mission|Offers")
	FOnMissionOffersChanged OnOffersChanged;

	/** Progress of an objective of the running mission (event objectives count, others are 0 or 1). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool GetObjectiveProgress(FGameplayTag ObjectiveTag, int32& Current, int32& Target) const;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionObjectiveProgress OnObjectiveProgress;

	/** Moves the ship clock forward (debug, or an event that costs time). */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void AdvanceClock(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Mission")
	EMissionRunState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Mission")
	UMissionDefinition* GetActiveMission() const { return ActiveMission; }

	/** True while Ready, Outbound or Returning. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsMissionRunning() const;

	/** Seconds since the problem appeared. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	float GetElapsedTime() const;

	/** 0 at start, +1 per escalation cue (bRaisesPressure) fired. Read it for creature activity, music... */
	UFUNCTION(BlueprintPure, Category = "Mission")
	int32 GetPressureLevel() const { return PressureLevel; }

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

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionPressureChanged OnPressureChanged;

	//~ USubsystem
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void SetState(EMissionRunState NewState);
	void TickMission();
	void FinishMission(EMissionRunState FinalState);
	/** Returning + player inside the return area = Succeeded. */
	void TrySucceed();

	/** Fires every cue of this trigger not fired yet. Filter = AreaTag / ObjectiveTag when relevant. */
	void FireCues(EMissionCueTrigger Trigger, FGameplayTag Filter = FGameplayTag());
	void FireCue(int32 CueIndex);

	void Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag = FGameplayTag()) const;

	void SubscribeEventObjectives();
	void UnsubscribeEventObjectives();
	void HandleObjectiveEvent(int32 ObjectiveIndex, const struct FEventContext& Context);
	void GrantReward();

	UFUNCTION()
	void HandleClockRebased(double Delta);

	class UGameClockSubsystem* GetClock() const;

	FGameplayTag GetStartArea() const;
	FGameplayTag GetReturnArea() const;
	double Now() const;

	UPROPERTY()
	TObjectPtr<UMissionDefinition> ActiveMission = nullptr;

	EMissionRunState State = EMissionRunState::None;

	FGameplayTagContainer CompletedObjectives;
	TSet<int32> FiredCues;

	double StartTime = 0.0;
	double ClockOffset = 0.0;
	int32 PressureLevel = 0;
	bool bLeftStartArea = false;
	/** Areas the player is inside right now (volumes can overlap). */
	TMap<FGameplayTag, int32> AreasInside;

	FTimerHandle TickHandle;

	UPROPERTY()
	TArray<TObjectPtr<UMissionDefinition>> Offers;

	/** Events counted per event objective (index in EventObjectives). */
	TMap<int32, int32> EventObjectiveCounts;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventObjectiveHandles;
};
