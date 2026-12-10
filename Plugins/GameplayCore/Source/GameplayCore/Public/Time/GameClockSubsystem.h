#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "GameplayTagContainer.h"
#include "GameClockSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameClockDayChanged, int32, NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGameClockHourChanged, int32, NewHour, int32, Day);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameClockJumped, double, SecondsSkipped);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameClockPausedChanged, bool, bPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameClockRebased, double, Delta);

/** Blueprint callback of ScheduleIn / ScheduleAt. */
DECLARE_DYNAMIC_DELEGATE_OneParam(FGameClockEventDelegate, int32, Handle);

/** What a save keeps of the clock (see UGameClockSubsystem::GetSaveData). */
USTRUCT(BlueprintType)
struct GAMEPLAYCORE_API FGameClockSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Game Clock")
	double GameTimeSeconds = 0.0;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Game Clock")
	float TimeScale = 1.f;
};

/**
 * The game's own clock: time that only moves while the game runs (stops when the game is paused,
 * follows time dilation, can be sped up, slowed down or jumped forward). In Millionnaires it is the
 * ship clock: it always runs, missions, incidents, hunger and the Dispatch read it.
 *
 * - Time is counted in game seconds since the start of the game (GetGameTimeSeconds). A game day
 *   lasts DayLengthSeconds (Project Settings > Game > Game Clock), so a day can be 30 real minutes.
 * - Day / hour changes are broadcast (delegates + event bus Event.Clock.DayChanged / HourChanged).
 * - ScheduleIn / ScheduleAt call back at a given game time, even after AdvanceTime jumps over it.
 *   Scheduled calls are not saved: whoever scheduled them schedules them again after a load.
 * - PauseClock(Reason) / ResumeClock(Reason): several systems can hold the clock at once
 *   (a cutscene and a menu): it runs again when every reason is released.
 * - Saved through GetSaveData / RestoreSaveData (the GameClockSaveBridge plugin does it with SaveFramework).
 *
 * Lives on the game instance, so the time survives level changes.
 */
UCLASS()
class GAMEPLAYCORE_API UGameClockSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	//~ USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

	/** Shortcut for Blueprint-less C++ callers. Null outside a game. */
	static UGameClockSubsystem* Get(const UObject* WorldContextObject);

	// ---- Reading the time ----

	/** Game seconds since the game started. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	double GetGameTimeSeconds() const { return GameTimeSeconds; }

	/** Day number, starting at 1. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	int32 GetDay() const;

	/** Hour of the current day, 0..23. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	int32 GetHour() const;

	/** Minute of the current hour, 0..59. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	int32 GetMinute() const;

	/** 0 at midnight, 0.5 at noon, just under 1 before the next midnight. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	float GetTimeOfDay01() const;

	/** "Day 3 - 14:05". */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	FText GetDisplayText() const;

	/** Game seconds in one game day. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	double GetDayLengthSeconds() const;

	/** Converts in-fiction hours (2.5 = two hours and a half) to game seconds, with the current day length. */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	double HoursToGameSeconds(float Hours) const;

	// ---- Controlling the time ----

	/** Game seconds per real second (1 = normal, 0 = frozen, 10 = fast forward). */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	float GetTimeScale() const { return TimeScale; }

	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	void SetTimeScale(float NewTimeScale);

	/** True while at least one reason holds the clock (the game being paused also stops it). */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	bool IsPaused() const { return PauseReasons.Num() > 0; }

	/** Holds the clock until ResumeClock(Reason). Several reasons can be held at once. */
	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	void PauseClock(FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	void ResumeClock(FName Reason);

	/** Jumps forward (sleeping, a long repair, a metro ride, debug). Scheduled calls in between fire in order. */
	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	void AdvanceTime(double Seconds);

	/** Sets the time directly (new game, load). Does not fire scheduled calls or day/hour events: every
	 *  scheduled call keeps its remaining delay, and OnTimeRebased tells systems that store game times
	 *  (an incident's start time...) to shift them by the same delta. */
	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	void SetGameTime(double NewGameTimeSeconds);

	// ---- Scheduling ----

	/** Calls Event in DelaySeconds of game time. Returns a handle (> 0) for CancelScheduled. */
	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	int32 ScheduleIn(double DelaySeconds, FGameClockEventDelegate Event);

	/** Calls Event at the given game time (now if it is already past). */
	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	int32 ScheduleAt(double GameTime, FGameClockEventDelegate Event);

	/** C++ version. The call is dropped if Owner is destroyed first. */
	int32 ScheduleNativeAt(double GameTime, const UObject* Owner, TFunction<void()> Callback);
	int32 ScheduleNativeIn(double DelaySeconds, const UObject* Owner, TFunction<void()> Callback);

	UFUNCTION(BlueprintCallable, Category = "Game Clock")
	void CancelScheduled(int32 Handle);

	/** Game time at which Handle fires, or -1 if it is not scheduled (anymore). */
	UFUNCTION(BlueprintPure, Category = "Game Clock")
	double GetScheduledTime(int32 Handle) const;

	// ---- Save ----

	UFUNCTION(BlueprintPure, Category = "Game Clock|Save")
	FGameClockSaveData GetSaveData() const;

	UFUNCTION(BlueprintCallable, Category = "Game Clock|Save")
	void RestoreSaveData(const FGameClockSaveData& Data);

	// ---- Events ----

	UPROPERTY(BlueprintAssignable, Category = "Game Clock")
	FOnGameClockDayChanged OnDayChanged;

	UPROPERTY(BlueprintAssignable, Category = "Game Clock")
	FOnGameClockHourChanged OnHourChanged;

	/** AdvanceTime jumped forward (not fired by normal ticking). */
	UPROPERTY(BlueprintAssignable, Category = "Game Clock")
	FOnGameClockJumped OnTimeJumped;

	UPROPERTY(BlueprintAssignable, Category = "Game Clock")
	FOnGameClockPausedChanged OnPausedChanged;

	/** SetGameTime / RestoreSaveData moved the time by Delta without it passing. Systems that store
	 *  absolute game times shift them by Delta (scheduled calls are already shifted). */
	UPROPERTY(BlueprintAssignable, Category = "Game Clock")
	FOnGameClockRebased OnTimeRebased;

private:
	struct FScheduledCall
	{
		int32 Handle = 0;
		double FireTime = 0.0;
		TFunction<void()> NativeCallback;
		FGameClockEventDelegate BlueprintCallback;
		TWeakObjectPtr<const UObject> Owner;
		bool bHasOwner = false;
	};

	/** Moves the time to NewTime, firing scheduled calls and day / hour changes on the way. */
	void MoveTimeTo(double NewTime);
	void FireDueCalls(double UpTo);
	void BroadcastCalendarChanges(int64 OldHourIndex, int64 NewHourIndex);
	int32 AddScheduled(FScheduledCall&& Call);
	int64 GetHourIndex(double Time) const;
	void PublishOnBus(const FGameplayTag& EventTag) const;

	double GameTimeSeconds = 0.0;
	float TimeScale = 1.f;
	bool bInitialized = false;

	TSet<FName> PauseReasons;

	/** Sorted by FireTime (earliest first). */
	TArray<FScheduledCall> Scheduled;
	int32 NextHandle = 1;
};
