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

/** How far one mission is: kept while it waits on the dashboard, runs, or is put back there. */
USTRUCT()
struct SHIPMISSION_API FMissionProgress
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UMissionDefinition> Mission = nullptr;

	/** Clock time when the problem appeared. */
	double StartTime = 0.0;

	/** Indexes of the cues already fired: they never fire twice for one problem. */
	TSet<int32> FiredCues;

	int32 PressureLevel = 0;
	FGameplayTagContainer CompletedObjectives;

	/** Events counted per event objective (index in EventObjectives). */
	TMap<int32, int32> EventCounts;
};

/** What a save keeps of one mission. */
USTRUCT()
struct SHIPMISSION_API FMissionProgressSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TSoftObjectPtr<UMissionDefinition> Mission;

	/** Seconds since the problem appeared, at save time. */
	UPROPERTY(SaveGame)
	double ElapsedSeconds = 0.0;

	UPROPERTY(SaveGame)
	TArray<int32> FiredCues;

	UPROPERTY(SaveGame)
	int32 PressureLevel = 0;

	UPROPERTY(SaveGame)
	FGameplayTagContainer CompletedObjectives;

	UPROPERTY(SaveGame)
	TMap<int32, int32> EventCounts;
};

/** The dashboard and the running mission, for a save (see MissionSaveBridge). */
USTRUCT()
struct SHIPMISSION_API FMissionRunSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FMissionProgressSaveData> Offers;

	/** Ready, Outbound or Returning; None when no mission ran. */
	UPROPERTY(SaveGame)
	EMissionRunState State = EMissionRunState::None;

	UPROPERTY(SaveGame)
	FMissionProgressSaveData Running;

	UPROPERTY(SaveGame)
	bool bLeftStartArea = false;

	/** Who has what must still be brought back (see SetReturnHolder). */
	UPROPERTY(SaveGame)
	FName ReturnHolder;
};

/** Something another system adds to a mission on the dashboard: parts to bring, time left... Not saved. */
USTRUCT(BlueprintType)
struct SHIPMISSION_API FMissionNote
{
	GENERATED_BODY()

	/** Who wrote it: writing again replaces it. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission")
	FName Source;

	/** Short, next to the title ("LESS THAN 5 MIN"). Optional. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission")
	FText Status;

	/** Under the briefing. Optional. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission")
	TArray<FText> Lines;

	/** Somebody else is working on it. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission")
	bool bHelpOnTheWay = false;
};

/** Something to fetch before coming back ends the mission. */
struct FMissionReturnHold
{
	/** What to do ("Get the repair log from Mara"). */
	FText Text;
	/** Where, when it is known. */
	TOptional<FVector> Location;
};

/** False = nothing holds the mission any more. */
DECLARE_DELEGATE_RetVal_TwoParams(bool, FDescribeReturnHold, FName /*Holder*/, FMissionReturnHold& /*OutHold*/);
DECLARE_MULTICAST_DELEGATE(FOnMissionObjectivesPlaced);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnEditMissionCue, const UMissionDefinition* /*Mission*/, FMissionCue& /*Cue*/);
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
 * - Offers: problems waiting on the dashboard (OfferMission). Their clock runs too: the player picks one
 *   (TakeMission) and it starts with the time already lost. Escalation steps missed meanwhile apply at
 *   once, without their voice line (nobody announces an old piece of news).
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
	/** Starts a mission. The clock starts now, or when it was offered if it was waiting on the dashboard.
	 *  Returns false if one is already running or Mission is null. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool StartMission(UMissionDefinition* Mission);

	/** The player picks a mission of the dashboard. Same as StartMission, but if another one is running
	 *  and the player has not left yet, that one goes back on the dashboard (its clock keeps running).
	 *  False once the player is out with another mission. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool TakeMission(UMissionDefinition* Mission);

	/** True if TakeMission would work now. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool CanTakeMission(const UMissionDefinition* Mission) const;

	/** Puts the running mission back on the dashboard with everything done so far and its clock running:
	 *  a team is sent instead, or the player gives it up for now. False once it only remains to come back. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool PostponeMission();

	/** The problem was fixed another way: out = the objectives left count as done (come back);
	 *  still in the start area = the mission is aborted. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void ResolveMissionExternally();

	/** Cancels the running mission (no success, no failure). */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void AbortMission();

	/** The game decides the mission is lost (zone lost, crew member dead...). */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void FailMission();

	/** Too late for this problem. Running = FailMission. Waiting on the dashboard = taken off it, with its
	 *  OnFailed cues and Event.Mission.Lost. False if it is neither. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool LoseMission(UMissionDefinition* Mission);

	/** Plays a cue that is not in the mission's list (voice, subtitle, power), as one of its own would. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void PlayCue(UMissionDefinition* Mission, const FMissionCue& Cue);

	/** Marks an objective of the running mission as done. Ignored if it is not one of its objectives, or
	 *  if a step before it is not done (UMissionDefinition::Steps). */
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

	/** Adds a note to a mission on the dashboard, or replaces the one of this Source. An empty status and
	 *  no line removes it. bHelpOnTheWay: somebody else is working on that problem (a Dispatch team). */
	UFUNCTION(BlueprintCallable, Category = "Mission|Offers")
	void SetMissionNote(const UMissionDefinition* Mission, FName Source, const FText& Status, const TArray<FText>& Lines, bool bHelpOnTheWay = false);

	/** True if a note says that somebody else is working on it. */
	UFUNCTION(BlueprintPure, Category = "Mission|Offers")
	bool IsHelpOnTheWay(const UMissionDefinition* Mission) const;

	UFUNCTION(BlueprintPure, Category = "Mission|Offers")
	TArray<FMissionNote> GetMissionNotes(const UMissionDefinition* Mission) const;

	// ---- What the level holds ----

	/** True if the level has a Mission Objective component for each of the mission's Objective Tags. A
	 *  mission without them cannot be finished. Event objectives are taken for granted. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool AreObjectivesPlaced(const UMissionDefinition* Mission) const;

	/** Called by the objective components of the level. */
	void AddPlacedObjective(const FGameplayTag& ObjectiveTag);
	void RemovePlacedObjective(const FGameplayTag& ObjectiveTag);

	/** An objective component appeared (level loaded, actor spawned). */
	FOnMissionObjectivesPlaced OnObjectivesPlaced;

	/** Progress of an objective of the running mission (event objectives count, others are 0 or 1). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool GetObjectiveProgress(FGameplayTag ObjectiveTag, int32& Current, int32& Target) const;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionObjectiveProgress OnObjectiveProgress;

	/** Seconds since the problem of an offered or running mission appeared. 0 for the others. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	float GetTimeSinceProblem(const UMissionDefinition* Mission) const;

	FMissionRunSaveData GetSaveData() const;

	/** Puts the dashboard and the running mission back. No cue fires again. */
	void RestoreSaveData(const FMissionRunSaveData& Data);

	/** The player is inside the control room (the return area of the running mission). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsPlayerHome() const { return AreasInside.Contains(GetReturnArea()); }

	/** The repair is done, but something stayed with Holder: coming back does not end the mission before it is
	 *  fetched. None = nothing left to fetch (ends the mission if the player is home). Only while Returning.
	 *  Saved, and without effect if nobody answers DescribeReturnHold: a disabled plugin blocks nothing. */
	void SetReturnHolder(FName Holder);
	FName GetReturnHolder() const { return ReturnHolder; }

	/** What must be fetched before coming back. False = just come back. */
	bool GetReturnHold(FMissionReturnHold& OutHold) const;

	/** Bound by the system that calls SetReturnHolder. */
	FDescribeReturnHold DescribeReturnHold;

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

	/** True if ObjectiveTag belongs to the running mission, is not done yet, and its turn has come
	 *  (UMissionDefinition::Steps). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsObjectivePending(FGameplayTag ObjectiveTag) const;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionStateChanged OnMissionStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionObjectiveCompleted OnObjectiveCompleted;

	/** A cue fired: play its voice, show its subtitle, cut or restore power... */
	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionCueFired OnMissionCue;

	/** A cue is about to fire: a listener may change who says it and what (empty subtitle = said by
	 *  someone else). Its other effects (power, pressure) are not theirs to touch. */
	FOnEditMissionCue OnEditCue;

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
	/** Returning + player inside the return area + nothing left to fetch = Succeeded. */
	void TrySucceed();

	/** Fires every cue of this trigger not fired yet. Filter = AreaTag / ObjectiveTag when relevant. */
	void FireCues(EMissionCueTrigger Trigger, FGameplayTag Filter = FGameplayTag());
	/** bSilent: the effects only (power, pressure), not the voice line and its subtitle. */
	void FireCue(int32 CueIndex, bool bSilent = false);
	/** Applies the escalation steps whose time passed while the mission waited on the dashboard. */
	void CatchUpEscalation();

	/** Stops the running mission and keeps it on the dashboard. */
	void MoveRunningToOffers();

	int32 FindOffer(const UMissionDefinition* Mission) const;
	/** The running mission as an offer. */
	FMissionProgress MakeProgress() const;
	static FMissionProgressSaveData ToSaveData(const FMissionProgress& Progress, double Now);
	/** False if the mission asset no longer exists. */
	static bool FromSaveData(const FMissionProgressSaveData& Data, double Now, FMissionProgress& OutProgress);

	void Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag = FGameplayTag()) const;
	void PublishFor(UMissionDefinition* Mission, const FGameplayTag& EventTag, const FGameplayTag& ExtraTag, bool bWithPayload) const;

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
	FName ReturnHolder;
	/** Areas the player is inside right now (volumes can overlap). */
	TMap<FGameplayTag, int32> AreasInside;

	FTimerHandle TickHandle;

	UPROPERTY()
	TArray<FMissionProgress> Offers;

	/** Notes per mission (see SetMissionNote). */
	TMap<TWeakObjectPtr<const UMissionDefinition>, TArray<FMissionNote>> Notes;

	/** Objective components in the level, per tag. */
	TMap<FGameplayTag, int32> PlacedObjectives;

	/** Events counted per event objective (index in EventObjectives). */
	TMap<int32, int32> EventObjectiveCounts;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventObjectiveHandles;
};
