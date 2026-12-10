#include "PlanetWeatherSubsystem.h"

#include "PlanetWeatherEventDefinition.h"
#include "PlanetWeatherLog.h"
#include "PlanetWeatherSettings.h"
#include "PlanetWeatherTags.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Event/GameplayEventBus.h"
#include "Text/GameTextSettings.h"
#include "Time/GameClockSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "StructUtils/InstancedStruct.h"

#define LOCTEXT_NAMESPACE "PlanetWeather"

bool UPlanetWeatherSubsystem::bDebugDraw = false;

namespace PlanetWeatherPrivate
{
	/** Fade used by StopEvent when not immediate (game hours). */
	constexpr float StopFadeHours = 0.25f;
	/** Strikes / glitches never come faster than this when the channel is weak. */
	constexpr float MinChannelForTimers = 0.15f;
}

// ---------------------------------------------------------------------------------------------
// Life
// ---------------------------------------------------------------------------------------------

void UPlanetWeatherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameClockSubsystem* Clock = Collection.InitializeDependency<UGameClockSubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("PlanetWeather"), this);
	}
	if (Clock)
	{
		Clock->OnTimeRebased.AddDynamic(this, &UPlanetWeatherSubsystem::HandleClockRebased);
		bClockBound = true;
	}
	Rng.Initialize(static_cast<int32>(FDateTime::Now().GetTicks() & 0x7fffffff));
	LoadDefinitions();
}

void UPlanetWeatherSubsystem::Deinitialize()
{
	if (bClockBound)
	{
		if (UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
		{
			Clock->OnTimeRebased.RemoveDynamic(this, &UPlanetWeatherSubsystem::HandleClockRebased);
		}
		bClockBound = false;
	}
	Events.Reset();
	Effects.Reset();
	Super::Deinitialize();
}

UPlanetWeatherSubsystem* UPlanetWeatherSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPlanetWeatherSubsystem>() : nullptr;
}

void UPlanetWeatherSubsystem::LoadDefinitions()
{
	Definitions.Reset();
	for (const TSoftObjectPtr<UPlanetWeatherEventDefinition>& Soft : GetDefault<UPlanetWeatherSettings>()->Events)
	{
		if (UPlanetWeatherEventDefinition* Definition = Soft.LoadSynchronous())
		{
			Definitions.AddUnique(Definition);
		}
		else if (!Soft.IsNull())
		{
			UE_LOG(LogPlanetWeather, Warning, TEXT("Weather event %s could not be loaded."), *Soft.ToString());
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------------------------

TStatId UPlanetWeatherSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPlanetWeatherSubsystem, STATGROUP_Tickables);
}

ETickableTickType UPlanetWeatherSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UPlanetWeatherSubsystem::IsTickable() const
{
	const UWorld* World = GetTickableGameObjectWorld();
	return World && World->IsGameWorld() && !World->IsPaused();
}

UWorld* UPlanetWeatherSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

double UPlanetWeatherSubsystem::Now() const
{
	if (const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		return Clock->GetGameTimeSeconds();
	}
	const UWorld* World = GetTickableGameObjectWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

double UPlanetWeatherSubsystem::HoursToSeconds(float Hours) const
{
	if (const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr)
	{
		return Clock->HoursToGameSeconds(Hours);
	}
	return static_cast<double>(Hours) * 3600.0;
}

void UPlanetWeatherSubsystem::Tick(float DeltaTime)
{
	const double Time = Now();
	const UPlanetWeatherSettings* Settings = GetDefault<UPlanetWeatherSettings>();

	if (NextRollTime < 0.0)
	{
		NextRollTime = Time + HoursToSeconds(Settings->FirstEventAfterHours);
	}
	if (Settings->bEnabled && RandomPauseReasons.Num() == 0 && Time >= NextRollTime)
	{
		TryRoll(Time);
	}

	UpdateEvents(Time);
	RecomputeEffects();
	RollStrikesAndGlitches(DeltaTime);

	if (bDebugDraw && GEngine)
	{
		FString Text = FString::Printf(TEXT("Weather  next roll in %.0f s  "), NextRollTime - Time);
		for (const FPlanetWeatherActiveEvent& Event : Events)
		{
			Text += FString::Printf(TEXT("\n  %s  %s  %.2f  start %+.0f s  end %+.0f s"),
				Event.Definition ? *Event.Definition->GetName() : TEXT("?"),
				*StaticEnum<EPlanetWeatherPhase>()->GetNameStringByValue(static_cast<int64>(Event.Phase)),
				Event.Intensity, Event.StartTime - Time, Event.EndTime - Time);
		}
		for (const TPair<FGameplayTag, float>& Pair : Effects)
		{
			Text += FString::Printf(TEXT("\n  %s = %.2f"), *Pair.Key.ToString(), Pair.Value);
		}
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor(150, 210, 255), Text);
	}
}

void UPlanetWeatherSubsystem::TryRoll(double Time)
{
	const UPlanetWeatherSettings* Settings = GetDefault<UPlanetWeatherSettings>();
	int32 RandomCount = 0;
	for (const FPlanetWeatherActiveEvent& Event : Events)
	{
		RandomCount += Event.bForced ? 0 : 1;
	}
	if (RandomCount >= Settings->MaxSimultaneousEvents)
	{
		// Sky busy: try again a little later.
		NextRollTime = Time + HoursToSeconds(0.5f);
		return;
	}

	UPlanetWeatherEventDefinition* Definition = PickDefinition();
	const float Interval = Rng.FRandRange(FMath::Min(Settings->IntervalHours.X, Settings->IntervalHours.Y),
		FMath::Max(Settings->IntervalHours.X, Settings->IntervalHours.Y));
	NextRollTime = Time + HoursToSeconds(FMath::Max(Interval, 0.25f));
	if (Definition)
	{
		AddEvent(Definition, Time, -1.f, false);
	}
}

UPlanetWeatherEventDefinition* UPlanetWeatherSubsystem::PickDefinition() const
{
	const UGameClockSubsystem* Clock = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameClockSubsystem>() : nullptr;
	const int32 Day = Clock ? Clock->GetDay() : 1;
	const double Time = Now();

	TArray<UPlanetWeatherEventDefinition*> Candidates;
	float TotalWeight = 0.f;
	for (UPlanetWeatherEventDefinition* Definition : Definitions)
	{
		if (!Definition || !Definition->bRandom || Definition->Weight <= 0.f || Day < Definition->MinDay)
		{
			continue;
		}
		if (const double* Until = CooldownUntil.Find(Definition); Until && Time < *Until)
		{
			continue;
		}
		const bool bAlreadyThere = Events.ContainsByPredicate([Definition](const FPlanetWeatherActiveEvent& Event)
		{
			return Event.Definition == Definition;
		});
		if (bAlreadyThere)
		{
			continue;
		}
		Candidates.Add(Definition);
		TotalWeight += Definition->Weight;
	}
	if (Candidates.Num() == 0 || TotalWeight <= 0.f)
	{
		return nullptr;
	}
	float Roll = Rng.FRandRange(0.f, TotalWeight);
	for (UPlanetWeatherEventDefinition* Candidate : Candidates)
	{
		Roll -= Candidate->Weight;
		if (Roll <= 0.f)
		{
			return Candidate;
		}
	}
	return Candidates.Last();
}

FGuid UPlanetWeatherSubsystem::AddEvent(UPlanetWeatherEventDefinition* Definition, double Time, float LeadHours, bool bForced)
{
	if (!Definition)
	{
		return FGuid();
	}
	Definitions.AddUnique(Definition);

	const FVector2D Lead = Definition->ForecastLeadHours;
	const float LeadH = LeadHours >= 0.f ? LeadHours : Rng.FRandRange(FMath::Min(Lead.X, Lead.Y), FMath::Max(Lead.X, Lead.Y));
	const FVector2D Dur = Definition->DurationHours;
	const float DurationH = FMath::Max(0.05f, Rng.FRandRange(FMath::Min(Dur.X, Dur.Y), FMath::Max(Dur.X, Dur.Y)));

	FPlanetWeatherActiveEvent Event;
	Event.Id = FGuid::NewGuid();
	Event.Definition = Definition;
	Event.ForecastTime = Time;
	Event.StartTime = Time + HoursToSeconds(FMath::Max(LeadH, 0.f));
	Event.EndTime = Event.StartTime + HoursToSeconds(DurationH);
	const FVector2D Lat = Definition->SiteLatitude;
	Event.Site = FVector2D(Rng.FRandRange(FMath::Min(Lat.X, Lat.Y), FMath::Max(Lat.X, Lat.Y)), Rng.FRandRange(0.f, 360.f));
	Event.Seed = Rng.RandHelper(1 << 20);
	Event.Phase = EPlanetWeatherPhase::Forecast;
	Event.bForced = bForced;
	Events.Add(Event);

	UE_LOG(LogPlanetWeather, Log, TEXT("Forecast %s: starts in %.2f h, lasts %.2f h."), *Definition->GetName(), LeadH, DurationH);
	OnEventChanged.Broadcast(Event, EPlanetWeatherPhase::Forecast);
	Publish(PlanetWeatherTags::Event_Weather_Forecast, &Event, LeadH, FName(*Event.Id.ToString()));
	if (LeadH > 0.f)
	{
		Announce(Definition->ForecastAnnouncement);
	}
	return Event.Id;
}

void UPlanetWeatherSubsystem::UpdateEvents(double Time)
{
	TArray<FPlanetWeatherActiveEvent> PendingChanges;
	for (int32 Index = 0; Index < Events.Num(); ++Index)
	{
		FPlanetWeatherActiveEvent& Event = Events[Index];
		const UPlanetWeatherEventDefinition* Definition = Event.Definition;
		if (!Definition)
		{
			continue;
		}

		const double Length = FMath::Max(Event.EndTime - Event.StartTime, 1.0);
		const float T01 = static_cast<float>((Time - Event.StartTime) / Length);
		float Strength = Definition->EvaluateEnvelope(T01);
		if (Strength > 0.f && Definition->Gustiness > 0.f)
		{
			// Slow gusts on the game clock (about one swell per in-fiction quarter hour).
			const float Swell = 0.5f + 0.5f * FMath::PerlinNoise1D(static_cast<float>(Time / FMath::Max(HoursToSeconds(0.25f), 1.0)) + Event.Seed * 0.013f);
			Strength *= 1.f - Definition->Gustiness * (1.f - Swell);
		}
		Event.Intensity = FMath::Clamp(Strength, 0.f, 1.f);

		EPlanetWeatherPhase Wanted = EPlanetWeatherPhase::Forecast;
		if (Time >= Event.EndTime)
		{
			Wanted = EPlanetWeatherPhase::Over;
		}
		else if (Time >= Event.StartTime)
		{
			const float InEnd = Definition->Envelope ? 0.3f : Definition->RampInFraction;
			const float OutStart = Definition->Envelope ? 0.7f : 1.f - Definition->RampOutFraction;
			Wanted = T01 < InEnd ? EPlanetWeatherPhase::RampIn : (T01 < OutStart ? EPlanetWeatherPhase::Peak : EPlanetWeatherPhase::RampOut);
		}
		// Phases only move forward (a skipped one is still announced, in order). Listeners are
		// called after the loop: they may add or stop events.
		while (Event.Phase < Wanted)
		{
			Event.Phase = static_cast<EPlanetWeatherPhase>(static_cast<uint8>(Event.Phase) + 1);
			if (Event.Phase == EPlanetWeatherPhase::Over)
			{
				Event.Intensity = 0.f;
			}
			PendingChanges.Add(Event);
		}
	}

	for (int32 Index = Events.Num() - 1; Index >= 0; --Index)
	{
		if (Events[Index].Phase == EPlanetWeatherPhase::Over)
		{
			if (UPlanetWeatherEventDefinition* Definition = Events[Index].Definition)
			{
				CooldownUntil.Add(Definition, Time + HoursToSeconds(Definition->CooldownHours));
			}
			Events.RemoveAt(Index);
		}
	}

	for (const FPlanetWeatherActiveEvent& Change : PendingChanges)
	{
		NotifyPhase(Change);
	}
}

void UPlanetWeatherSubsystem::NotifyPhase(const FPlanetWeatherActiveEvent& Event)
{
	const UPlanetWeatherEventDefinition* Definition = Event.Definition;
	const FName IdName(*Event.Id.ToString());
	switch (Event.Phase)
	{
	case EPlanetWeatherPhase::RampIn:
		UE_LOG(LogPlanetWeather, Log, TEXT("%s starts."), Definition ? *Definition->GetName() : TEXT("?"));
		Publish(PlanetWeatherTags::Event_Weather_Started, &Event, 0.f, IdName);
		if (Definition)
		{
			Announce(Definition->StartAnnouncement);
		}
		break;
	case EPlanetWeatherPhase::Peak:
		Publish(PlanetWeatherTags::Event_Weather_Peak, &Event, 1.f, IdName);
		break;
	case EPlanetWeatherPhase::Over:
		UE_LOG(LogPlanetWeather, Log, TEXT("%s is over."), Definition ? *Definition->GetName() : TEXT("?"));
		Publish(PlanetWeatherTags::Event_Weather_Ended, &Event, 0.f, IdName);
		if (Definition && Event.StartTime < Event.EndTime)
		{
			Announce(Definition->EndAnnouncement);
		}
		break;
	default:
		break;
	}
	OnEventChanged.Broadcast(Event, Event.Phase);
}

void UPlanetWeatherSubsystem::RecomputeEffects()
{
	Effects.Reset();
	for (const FPlanetWeatherActiveEvent& Event : Events)
	{
		if (!Event.Definition || Event.Intensity <= 0.f)
		{
			continue;
		}
		for (const FPlanetWeatherEffect& Entry : Event.Definition->Effects)
		{
			if (Entry.Effect.IsValid())
			{
				float& Value = Effects.FindOrAdd(Entry.Effect);
				Value = FMath::Min(1.f, Value + Entry.Amount * Event.Intensity);
			}
		}
	}
}

void UPlanetWeatherSubsystem::RollStrikesAndGlitches(float DeltaTime)
{
	const float Lightning = GetEffect(PlanetWeatherTags::Effect_Lightning);
	if (Lightning > 0.01f)
	{
		StrikeTimer -= DeltaTime;
		if (StrikeTimer <= 0.f)
		{
			TriggerStrike(Rng.FRandRange(0.35f, 1.f) * FMath::Sqrt(Lightning));
			FPlanetWeatherActiveEvent Source;
			FVector2D Interval(2.f, 9.f);
			if (GetStrongestEventFor(PlanetWeatherTags::Effect_Lightning, Source) && Source.Definition)
			{
				Interval = Source.Definition->StrikeIntervalSeconds;
			}
			StrikeTimer = Rng.FRandRange(FMath::Min(Interval.X, Interval.Y), FMath::Max(Interval.X, Interval.Y))
				/ FMath::Max(Lightning, PlanetWeatherPrivate::MinChannelForTimers);
		}
	}
	else
	{
		StrikeTimer = Rng.FRandRange(0.5f, 3.f);
	}

	const float Interference = GetEffect(PlanetWeatherTags::Effect_Interference);
	if (Interference > 0.01f)
	{
		GlitchTimer -= DeltaTime;
		if (GlitchTimer <= 0.f)
		{
			TriggerGlitch(Rng.FRandRange(0.4f, 1.f) * Interference, -1.f);
			FPlanetWeatherActiveEvent Source;
			FVector2D Interval(6.f, 20.f);
			if (GetStrongestEventFor(PlanetWeatherTags::Effect_Interference, Source) && Source.Definition)
			{
				Interval = Source.Definition->GlitchIntervalSeconds;
			}
			GlitchTimer = Rng.FRandRange(FMath::Min(Interval.X, Interval.Y), FMath::Max(Interval.X, Interval.Y))
				/ FMath::Max(Interference, PlanetWeatherPrivate::MinChannelForTimers);
		}
	}
	else
	{
		GlitchTimer = Rng.FRandRange(2.f, 6.f);
	}
}

// ---------------------------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------------------------

float UPlanetWeatherSubsystem::GetEffect(FGameplayTag Effect) const
{
	const float* Found = Effects.Find(Effect);
	return Found ? *Found : 0.f;
}

bool UPlanetWeatherSubsystem::GetStrongestEventFor(FGameplayTag Effect, FPlanetWeatherActiveEvent& OutEvent) const
{
	float Best = 0.f;
	for (const FPlanetWeatherActiveEvent& Event : Events)
	{
		const float Value = Event.Definition ? Event.Definition->GetEffectAmount(Effect) * Event.Intensity : 0.f;
		if (Value > Best)
		{
			Best = Value;
			OutEvent = Event;
		}
	}
	return Best > 0.f;
}

float UPlanetWeatherSubsystem::GetEventIntensity(FGuid EventId) const
{
	const FPlanetWeatherActiveEvent* Found = Events.FindByPredicate([&EventId](const FPlanetWeatherActiveEvent& Event)
	{
		return Event.Id == EventId;
	});
	return Found ? Found->Intensity : 0.f;
}

bool UPlanetWeatherSubsystem::IsKindRunning(FGameplayTag Kind) const
{
	return Events.ContainsByPredicate([&Kind](const FPlanetWeatherActiveEvent& Event)
	{
		return Event.Phase != EPlanetWeatherPhase::Forecast && Event.Phase != EPlanetWeatherPhase::Over
			&& Event.Definition && Event.Definition->Kind.MatchesTag(Kind);
	});
}

FVector UPlanetWeatherSubsystem::SiteToLocalDirection(FVector2D LatLongDegrees)
{
	const float Lat = FMath::DegreesToRadians(LatLongDegrees.X);
	const float Lon = FMath::DegreesToRadians(LatLongDegrees.Y);
	return FVector(FMath::Cos(Lat) * FMath::Cos(Lon), FMath::Cos(Lat) * FMath::Sin(Lon), FMath::Sin(Lat));
}

FPlanetWeatherForecast UPlanetWeatherSubsystem::MakeForecast(const FPlanetWeatherActiveEvent& Event, double Time) const
{
	FPlanetWeatherForecast Forecast;
	Forecast.Id = Event.Id;
	Forecast.Definition = Event.Definition;
	Forecast.Phase = Event.Phase;
	Forecast.Intensity = Event.Intensity;
	const double HourSeconds = FMath::Max(HoursToSeconds(1.f), 1.0);
	Forecast.HoursUntilStart = static_cast<float>(FMath::Max(0.0, Event.StartTime - Time) / HourSeconds);
	Forecast.HoursUntilEnd = static_cast<float>(FMath::Max(0.0, Event.EndTime - Time) / HourSeconds);
	if (Event.Definition)
	{
		Forecast.Kind = Event.Definition->Kind;
		Forecast.DisplayName = Event.Definition->DisplayName.IsEmpty() ? FText::FromName(Event.Definition->GetFName()) : Event.Definition->DisplayName;
		Forecast.Description = Event.Definition->Description;
	}

	FNumberFormattingOptions OneDecimal;
	OneDecimal.MinimumFractionalDigits = 0;
	OneDecimal.MaximumFractionalDigits = 1;
	switch (Event.Phase)
	{
	case EPlanetWeatherPhase::Forecast:
		Forecast.StatusText = FText::Format(GameText::Get(TEXT("PlanetWeather.Status.Forecast"), LOCTEXT("Status.Forecast", "{0} in {1} h")),
			Forecast.DisplayName, FText::AsNumber(Forecast.HoursUntilStart, &OneDecimal));
		break;
	case EPlanetWeatherPhase::RampOut:
		Forecast.StatusText = FText::Format(GameText::Get(TEXT("PlanetWeather.Status.Fading"), LOCTEXT("Status.Fading", "{0} fading")), Forecast.DisplayName);
		break;
	default:
		Forecast.StatusText = FText::Format(GameText::Get(TEXT("PlanetWeather.Status.Running"), LOCTEXT("Status.Running", "{0} in progress")), Forecast.DisplayName);
		break;
	}
	return Forecast;
}

TArray<FPlanetWeatherForecast> UPlanetWeatherSubsystem::GetForecasts() const
{
	const double Time = Now();
	TArray<FPlanetWeatherForecast> Result;
	for (const FPlanetWeatherActiveEvent& Event : Events)
	{
		Result.Add(MakeForecast(Event, Time));
	}
	Result.Sort([](const FPlanetWeatherForecast& A, const FPlanetWeatherForecast& B)
	{
		return A.HoursUntilStart < B.HoursUntilStart;
	});
	return Result;
}

FText UPlanetWeatherSubsystem::GetStatusText() const
{
	const TArray<FPlanetWeatherForecast> Forecasts = GetForecasts();
	if (Forecasts.Num() == 0)
	{
		return GameText::Get(TEXT("PlanetWeather.Status.Calm"), LOCTEXT("Status.Calm", "Clear sky"));
	}
	TArray<FText> Lines;
	for (const FPlanetWeatherForecast& Forecast : Forecasts)
	{
		Lines.Add(Forecast.StatusText);
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

// ---------------------------------------------------------------------------------------------
// Control
// ---------------------------------------------------------------------------------------------

FGuid UPlanetWeatherSubsystem::ForceEvent(UPlanetWeatherEventDefinition* Definition, float LeadHours)
{
	return AddEvent(Definition, Now(), LeadHours, true);
}

FGuid UPlanetWeatherSubsystem::ForceEventOfKind(FGameplayTag Kind, float LeadHours)
{
	for (UPlanetWeatherEventDefinition* Definition : Definitions)
	{
		if (Definition && Definition->Kind.MatchesTag(Kind))
		{
			return ForceEvent(Definition, LeadHours);
		}
	}
	UE_LOG(LogPlanetWeather, Warning, TEXT("No weather event of kind %s in Project Settings > Planet Weather > Events."), *Kind.ToString());
	return FGuid();
}

void UPlanetWeatherSubsystem::StopEvent(FGuid EventId, bool bImmediately)
{
	const double Time = Now();
	for (FPlanetWeatherActiveEvent& Event : Events)
	{
		if (Event.Id != EventId)
		{
			continue;
		}
		if (Event.Phase == EPlanetWeatherPhase::Forecast)
		{
			// Cancelled before it began: straight to Over (no Started, no end announcement).
			Event.StartTime = Time;
			Event.EndTime = Time;
			Event.Phase = EPlanetWeatherPhase::RampOut;
		}
		else if (bImmediately)
		{
			Event.EndTime = Time;
		}
		else
		{
			// Keep the current strength and fade it out: the event's remaining length becomes a short ramp out.
			const double Fade = HoursToSeconds(PlanetWeatherPrivate::StopFadeHours);
			Event.EndTime = FMath::Min(Event.EndTime, Time + Fade);
		}
	}
	UpdateEvents(Time);
	RecomputeEffects();
}

void UPlanetWeatherSubsystem::StopAll(bool bImmediately)
{
	TArray<FGuid> Ids;
	for (const FPlanetWeatherActiveEvent& Event : Events)
	{
		Ids.Add(Event.Id);
	}
	for (const FGuid& Id : Ids)
	{
		StopEvent(Id, bImmediately);
	}
}

void UPlanetWeatherSubsystem::SetRandomPaused(FName Reason, bool bPaused)
{
	if (bPaused)
	{
		RandomPauseReasons.Add(Reason);
	}
	else
	{
		RandomPauseReasons.Remove(Reason);
	}
}

void UPlanetWeatherSubsystem::TriggerStrike(float Strength)
{
	FPlanetWeatherStrike Strike;
	Strike.Strength = FMath::Clamp(Strength, 0.f, 1.f);
	FPlanetWeatherActiveEvent Source;
	if (GetStrongestEventFor(PlanetWeatherTags::Effect_Lightning, Source) && Source.Definition)
	{
		const FVector Center = SiteToLocalDirection(Source.Site);
		const float Spread = FMath::DegreesToRadians(Source.Definition->StormSizeDegrees * 1.2f);
		Strike.LocalDirection = Rng.VRandCone(Center, Spread);
		Strike.Color = Source.Definition->LightningColor;
		Strike.EventId = Source.Id;
	}
	else
	{
		Strike.LocalDirection = SiteToLocalDirection(FVector2D(Rng.FRandRange(-50.f, 50.f), Rng.FRandRange(0.f, 360.f)));
		Strike.Color = FLinearColor(0.75f, 0.85f, 1.f);
	}
	OnStrike.Broadcast(Strike);
	Publish(PlanetWeatherTags::Event_Weather_Strike, nullptr, Strike.Strength);
}

void UPlanetWeatherSubsystem::TriggerGlitch(float Strength, float Duration)
{
	const UPlanetWeatherSettings* Settings = GetDefault<UPlanetWeatherSettings>();
	const float S = FMath::Clamp(Strength, 0.f, 1.f);
	const float D = Duration > 0.f ? Duration
		: Rng.FRandRange(FMath::Min(Settings->GlitchDurationSeconds.X, Settings->GlitchDurationSeconds.Y),
			FMath::Max(Settings->GlitchDurationSeconds.X, Settings->GlitchDurationSeconds.Y)) * FMath::Lerp(0.5f, 1.f, S);
	OnGlitch.Broadcast(D, S);
	Publish(PlanetWeatherTags::Event_Weather_Glitch, nullptr, S, FName(*FString::FromInt(FMath::RoundToInt(D * 1000.f))));
}

void UPlanetWeatherSubsystem::ResetWeather()
{
	StopAll(true);
	Events.Reset();
	Effects.Reset();
	CooldownUntil.Reset();
	NextRollTime = Now() + HoursToSeconds(GetDefault<UPlanetWeatherSettings>()->FirstEventAfterHours);
}

// ---------------------------------------------------------------------------------------------
// Bus, announcements, clock
// ---------------------------------------------------------------------------------------------

void UPlanetWeatherSubsystem::Publish(const FGameplayTag& Tag, const FPlanetWeatherActiveEvent* Event, float Magnitude, FName Name) const
{
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !Tag.IsValid())
	{
		return;
	}
	FEventContext Context;
	Context.EventTag = Tag;
	Context.Magnitude = Magnitude;
	Context.Name = Name;
	const UWorld* World = GetTickableGameObjectWorld();
	Context.WorldTimeSeconds = World ? World->GetTimeSeconds() : 0.0;
	if (Event && Event->Definition)
	{
		Context.Payload = Event->Definition.Get();
		Context.AdditionalTags.AddTag(Event->Definition->Kind);
		for (const FPlanetWeatherEffect& Entry : Event->Definition->Effects)
		{
			Context.AdditionalTags.AddTag(Entry.Effect);
		}
	}
	Bus->Broadcast(Tag, Context);
}

void UPlanetWeatherSubsystem::Announce(const TSoftObjectPtr<USoundBase>& Sound)
{
	const FName TagName = GetDefault<UPlanetWeatherSettings>()->IntercomEventTag;
	if (Sound.IsNull() || TagName.IsNone())
	{
		return;
	}
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TagName, /*ErrorIfNotFound*/ false);
	UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	USoundBase* Loaded = Sound.LoadSynchronous();
	if (!Tag.IsValid() || !Bus || !Loaded)
	{
		return;
	}
	LoadedSounds.AddUnique(Loaded);
	FEventContext Context;
	Context.EventTag = Tag;
	Context.Payload = Loaded;
	Bus->Broadcast(Tag, Context);
}

void UPlanetWeatherSubsystem::HandleClockRebased(double Delta)
{
	for (FPlanetWeatherActiveEvent& Event : Events)
	{
		Event.ForecastTime += Delta;
		Event.StartTime += Delta;
		Event.EndTime += Delta;
	}
	for (TPair<TObjectPtr<UPlanetWeatherEventDefinition>, double>& Pair : CooldownUntil)
	{
		Pair.Value += Delta;
	}
	if (NextRollTime >= 0.0)
	{
		NextRollTime += Delta;
	}
}

// ---------------------------------------------------------------------------------------------
// Save
// ---------------------------------------------------------------------------------------------

FInstancedStruct UPlanetWeatherSubsystem::CaptureState_Implementation() const
{
	const double Time = Now();
	FPlanetWeatherSaveData Data;
	for (const FPlanetWeatherActiveEvent& Event : Events)
	{
		if (!Event.Definition)
		{
			continue;
		}
		FPlanetWeatherEventSave Saved;
		Saved.Id = Event.Id;
		Saved.Definition = Event.Definition;
		Saved.StartIn = Event.StartTime - Time;
		Saved.EndIn = Event.EndTime - Time;
		Saved.ForecastAgo = Time - Event.ForecastTime;
		Saved.Site = Event.Site;
		Saved.Seed = Event.Seed;
		Saved.Phase = static_cast<uint8>(Event.Phase);
		Saved.bForced = Event.bForced;
		Data.Events.Add(Saved);
	}
	for (const TPair<TObjectPtr<UPlanetWeatherEventDefinition>, double>& Pair : CooldownUntil)
	{
		if (Pair.Key && Pair.Value > Time)
		{
			Data.CooldownsLeft.Add(FSoftObjectPath(Pair.Key.Get()).ToString(), Pair.Value - Time);
		}
	}
	Data.NextRollIn = NextRollTime >= 0.0 ? NextRollTime - Time : -1.0;
	return FInstancedStruct::Make(Data);
}

void UPlanetWeatherSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FPlanetWeatherSaveData* Data = InState.GetPtr<FPlanetWeatherSaveData>();
	if (!Data)
	{
		return;
	}
	const double Time = Now();
	Events.Reset();
	for (const FPlanetWeatherEventSave& Saved : Data->Events)
	{
		UPlanetWeatherEventDefinition* Definition = Saved.Definition.LoadSynchronous();
		if (!Definition)
		{
			continue;
		}
		Definitions.AddUnique(Definition);
		FPlanetWeatherActiveEvent Event;
		Event.Id = Saved.Id.IsValid() ? Saved.Id : FGuid::NewGuid();
		Event.Definition = Definition;
		Event.ForecastTime = Time - Saved.ForecastAgo;
		Event.StartTime = Time + Saved.StartIn;
		Event.EndTime = Time + Saved.EndIn;
		Event.Site = Saved.Site;
		Event.Seed = Saved.Seed;
		Event.Phase = static_cast<EPlanetWeatherPhase>(FMath::Min<uint8>(Saved.Phase, static_cast<uint8>(EPlanetWeatherPhase::RampOut)));
		Event.bForced = Saved.bForced;
		Events.Add(Event);
	}
	CooldownUntil.Reset();
	for (const TPair<FString, double>& Pair : Data->CooldownsLeft)
	{
		if (UPlanetWeatherEventDefinition* Definition = Cast<UPlanetWeatherEventDefinition>(FSoftObjectPath(Pair.Key).TryLoad()))
		{
			CooldownUntil.Add(Definition, Time + Pair.Value);
		}
	}
	NextRollTime = Data->NextRollIn >= 0.0 ? Time + Data->NextRollIn : -1.0;
	RecomputeEffects();
}

#undef LOCTEXT_NAMESPACE
