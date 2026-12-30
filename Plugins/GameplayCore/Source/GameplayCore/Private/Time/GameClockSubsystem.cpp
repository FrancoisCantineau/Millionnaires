#include "Time/GameClockSubsystem.h"

#include "Time/GameClockSettings.h"
#include "Event/GameplayEventBus.h"
#include "Tags/CoreGameplayTags.h"
#include "GameplayCoreLog.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Text/GameTextSettings.h"

namespace GameClock
{
	static double DayLength()
	{
		const UGameClockSettings* Settings = GetDefault<UGameClockSettings>();
		return Settings ? FMath::Max(Settings->DayLengthSeconds, 60.0) : 1800.0;
	}
}

void UGameClockSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UGameClockSettings* Settings = GetDefault<UGameClockSettings>();
	TimeScale = Settings ? FMath::Max(Settings->DefaultTimeScale, 0.f) : 1.f;
	const float StartHour = Settings ? FMath::Clamp(Settings->StartHour, 0.f, 23.99f) : 8.f;
	GameTimeSeconds = GameClock::DayLength() * (StartHour / 24.0);
	bInitialized = true;
}

void UGameClockSubsystem::Deinitialize()
{
	bInitialized = false;
	Scheduled.Empty();
	PauseReasons.Empty();
	Super::Deinitialize();
}

UGameClockSubsystem* UGameClockSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UGameClockSubsystem>() : nullptr;
}

// ---------------------------------------------------------------------------------------------
// Ticking
// ---------------------------------------------------------------------------------------------

TStatId UGameClockSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGameClockSubsystem, STATGROUP_Tickables);
}

ETickableTickType UGameClockSubsystem::GetTickableTickType() const
{
	// The class default object must never tick; instances decide in IsTickable.
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UGameClockSubsystem::IsTickable() const
{
	if (!bInitialized || IsPaused() || TimeScale <= 0.f)
	{
		return false;
	}
	const UWorld* World = GetTickableGameObjectWorld();
	return World && World->IsGameWorld() && !World->IsPaused();
}

UWorld* UGameClockSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

void UGameClockSubsystem::Tick(float DeltaTime)
{
	if (DeltaTime <= 0.f)
	{
		return;
	}
	MoveTimeTo(GameTimeSeconds + static_cast<double>(DeltaTime) * TimeScale);
}

// ---------------------------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------------------------

double UGameClockSubsystem::GetDayLengthSeconds() const
{
	return GameClock::DayLength();
}

double UGameClockSubsystem::HoursToGameSeconds(float Hours) const
{
	return GameClock::DayLength() * (static_cast<double>(Hours) / 24.0);
}

int32 UGameClockSubsystem::GetDay() const
{
	return static_cast<int32>(FMath::FloorToDouble(GameTimeSeconds / GameClock::DayLength())) + 1;
}

float UGameClockSubsystem::GetTimeOfDay01() const
{
	const double Length = GameClock::DayLength();
	const double InDay = FMath::Fmod(GameTimeSeconds, Length);
	return static_cast<float>((InDay < 0.0 ? InDay + Length : InDay) / Length);
}

int32 UGameClockSubsystem::GetHour() const
{
	return FMath::Clamp(FMath::FloorToInt(GetTimeOfDay01() * 24.f), 0, 23);
}

int32 UGameClockSubsystem::GetMinute() const
{
	const float Hours = GetTimeOfDay01() * 24.f;
	return FMath::Clamp(FMath::FloorToInt((Hours - FMath::FloorToFloat(Hours)) * 60.f), 0, 59);
}

FText UGameClockSubsystem::GetDisplayText() const
{
	return FText::Format(GameText::Get(TEXT("GameClock.Display"), NSLOCTEXT("GameClock", "Display", "Day {0} - {1}:{2}")),
		FText::AsNumber(GetDay()),
		FText::FromString(FString::Printf(TEXT("%02d"), GetHour())),
		FText::FromString(FString::Printf(TEXT("%02d"), GetMinute())));
}

int64 UGameClockSubsystem::GetHourIndex(double Time) const
{
	const double HourLength = GameClock::DayLength() / 24.0;
	return static_cast<int64>(FMath::FloorToDouble(Time / HourLength));
}

// ---------------------------------------------------------------------------------------------
// Controlling
// ---------------------------------------------------------------------------------------------

void UGameClockSubsystem::SetTimeScale(float NewTimeScale)
{
	TimeScale = FMath::Max(NewTimeScale, 0.f);
}

void UGameClockSubsystem::PauseClock(FName Reason)
{
	const bool bWasPaused = IsPaused();
	PauseReasons.Add(Reason.IsNone() ? FName(TEXT("Default")) : Reason);
	if (!bWasPaused)
	{
		OnPausedChanged.Broadcast(true);
	}
}

void UGameClockSubsystem::ResumeClock(FName Reason)
{
	const bool bWasPaused = IsPaused();
	PauseReasons.Remove(Reason.IsNone() ? FName(TEXT("Default")) : Reason);
	if (bWasPaused && !IsPaused())
	{
		OnPausedChanged.Broadcast(false);
	}
}

void UGameClockSubsystem::AdvanceTime(double Seconds)
{
	if (Seconds <= 0.0)
	{
		return;
	}
	MoveTimeTo(GameTimeSeconds + Seconds);
	OnTimeJumped.Broadcast(Seconds);
}

void UGameClockSubsystem::SetGameTime(double NewGameTimeSeconds)
{
	const double NewTime = FMath::Max(NewGameTimeSeconds, 0.0);
	const double Delta = NewTime - GameTimeSeconds;
	GameTimeSeconds = NewTime;
	if (FMath::IsNearlyZero(Delta))
	{
		return;
	}

	// Scheduled calls keep their remaining delay (the order does not change).
	for (FScheduledCall& Call : Scheduled)
	{
		Call.FireTime += Delta;
	}
	OnTimeRebased.Broadcast(Delta);
}

void UGameClockSubsystem::MoveTimeTo(double NewTime)
{
	if (NewTime <= GameTimeSeconds)
	{
		return;
	}

	// Scheduled calls fire at their own time, in order, so a listener reading the clock sees the
	// time of its call, even when a jump crosses several of them.
	while (Scheduled.Num() > 0 && Scheduled[0].FireTime <= NewTime)
	{
		const double CallTime = FMath::Max(Scheduled[0].FireTime, GameTimeSeconds);
		if (CallTime > NewTime)
		{
			break;
		}
		const int64 OldHour = GetHourIndex(GameTimeSeconds);
		GameTimeSeconds = CallTime;
		BroadcastCalendarChanges(OldHour, GetHourIndex(GameTimeSeconds));
		FireDueCalls(CallTime);
	}

	// A callback may itself have jumped further (AdvanceTime): never move the time back.
	if (NewTime <= GameTimeSeconds)
	{
		return;
	}

	const int64 OldHour = GetHourIndex(GameTimeSeconds);
	GameTimeSeconds = NewTime;
	BroadcastCalendarChanges(OldHour, GetHourIndex(GameTimeSeconds));
}

void UGameClockSubsystem::FireDueCalls(double UpTo)
{
	// Pop first, call after: callbacks may schedule or cancel.
	TArray<FScheduledCall> Due;
	while (Scheduled.Num() > 0 && Scheduled[0].FireTime <= UpTo)
	{
		Due.Add(MoveTemp(Scheduled[0]));
		Scheduled.RemoveAt(0, 1, EAllowShrinking::No);
	}

	for (FScheduledCall& Call : Due)
	{
		if (Call.bHasOwner && !Call.Owner.IsValid())
		{
			continue;
		}
		if (Call.NativeCallback)
		{
			Call.NativeCallback();
		}
		else
		{
			Call.BlueprintCallback.ExecuteIfBound(Call.Handle);
		}
	}
}

void UGameClockSubsystem::BroadcastCalendarChanges(int64 OldHourIndex, int64 NewHourIndex)
{
	if (NewHourIndex <= OldHourIndex)
	{
		return;
	}

	// Every hour and day crossed is reported, in order: hourly effects (nests eating stocks, fires...)
	// count the hours of a jump too. The bus only hears the last hour.
	for (int64 HourIndex = OldHourIndex + 1; HourIndex <= NewHourIndex; ++HourIndex)
	{
		const int32 HourOfDay = static_cast<int32>(HourIndex % 24);
		const int32 Day = static_cast<int32>(HourIndex / 24) + 1;
		if (HourOfDay == 0)
		{
			OnDayChanged.Broadcast(Day);
			PublishOnBus(TAG_Event_Clock_DayChanged);
		}
		OnHourChanged.Broadcast(HourOfDay, Day);
	}
	PublishOnBus(TAG_Event_Clock_HourChanged);
}

void UGameClockSubsystem::PublishOnBus(const FGameplayTag& EventTag) const
{
	const UGameClockSettings* Settings = GetDefault<UGameClockSettings>();
	if (!Settings || !Settings->bPublishOnEventBus)
	{
		return;
	}

	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		FEventContext Context;
		Context.EventTag = EventTag;
		const UWorld* World = GetTickableGameObjectWorld();
		Context.WorldTimeSeconds = World ? World->GetTimeSeconds() : 0.0;
		Bus->Broadcast(EventTag, Context);
	}
}

// ---------------------------------------------------------------------------------------------
// Scheduling
// ---------------------------------------------------------------------------------------------

int32 UGameClockSubsystem::AddScheduled(FScheduledCall&& Call)
{
	Call.Handle = NextHandle++;
	if (NextHandle <= 0)
	{
		NextHandle = 1; // wrapped around after two billion calls
	}

	// Keep the list sorted; equal times keep their scheduling order.
	int32 Index = Scheduled.Num();
	while (Index > 0 && Scheduled[Index - 1].FireTime > Call.FireTime)
	{
		--Index;
	}
	const int32 Handle = Call.Handle;
	Scheduled.Insert(MoveTemp(Call), Index);
	return Handle;
}

int32 UGameClockSubsystem::ScheduleAt(double GameTime, FGameClockEventDelegate Event)
{
	if (!Event.IsBound())
	{
		return 0;
	}
	FScheduledCall Call;
	Call.FireTime = FMath::Max(GameTime, GameTimeSeconds);
	Call.BlueprintCallback = Event;
	Call.Owner = Event.GetUObject();
	Call.bHasOwner = Call.Owner.IsValid();
	return AddScheduled(MoveTemp(Call));
}

int32 UGameClockSubsystem::ScheduleIn(double DelaySeconds, FGameClockEventDelegate Event)
{
	return ScheduleAt(GameTimeSeconds + FMath::Max(DelaySeconds, 0.0), Event);
}

int32 UGameClockSubsystem::ScheduleNativeAt(double GameTime, const UObject* Owner, TFunction<void()> Callback)
{
	if (!Callback)
	{
		return 0;
	}
	FScheduledCall Call;
	Call.FireTime = FMath::Max(GameTime, GameTimeSeconds);
	Call.NativeCallback = MoveTemp(Callback);
	Call.Owner = Owner;
	Call.bHasOwner = Owner != nullptr;
	return AddScheduled(MoveTemp(Call));
}

int32 UGameClockSubsystem::ScheduleNativeIn(double DelaySeconds, const UObject* Owner, TFunction<void()> Callback)
{
	return ScheduleNativeAt(GameTimeSeconds + FMath::Max(DelaySeconds, 0.0), Owner, MoveTemp(Callback));
}

void UGameClockSubsystem::CancelScheduled(int32 Handle)
{
	if (Handle <= 0)
	{
		return;
	}
	Scheduled.RemoveAll([Handle](const FScheduledCall& Call) { return Call.Handle == Handle; });
}

double UGameClockSubsystem::GetScheduledTime(int32 Handle) const
{
	for (const FScheduledCall& Call : Scheduled)
	{
		if (Call.Handle == Handle)
		{
			return Call.FireTime;
		}
	}
	return -1.0;
}

// ---------------------------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------------------------

FGameClockSaveData UGameClockSubsystem::GetSaveData() const
{
	FGameClockSaveData Data;
	Data.GameTimeSeconds = GameTimeSeconds;
	Data.TimeScale = TimeScale;
	return Data;
}

void UGameClockSubsystem::RestoreSaveData(const FGameClockSaveData& Data)
{
	SetGameTime(Data.GameTimeSeconds);
	SetTimeScale(Data.TimeScale);
	UE_LOG(LogGameplayCore, Log, TEXT("[GameClock] Restored: %s"), *GetDisplayText().ToString());
}
