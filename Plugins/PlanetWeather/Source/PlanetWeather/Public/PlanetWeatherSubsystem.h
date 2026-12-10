#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/ISaveable.h"
#include "PlanetWeatherSubsystem.generated.h"

class UPlanetWeatherEventDefinition;
class USoundBase;

UENUM(BlueprintType)
enum class EPlanetWeatherPhase : uint8
{
	/** Announced, not started yet. */
	Forecast,
	RampIn,
	Peak,
	RampOut,
	Over
};

/** One weather event, forecast or running. */
USTRUCT(BlueprintType)
struct PLANETWEATHER_API FPlanetWeatherActiveEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FGuid Id;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	TObjectPtr<UPlanetWeatherEventDefinition> Definition = nullptr;

	/** Game clock times (seconds). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	double ForecastTime = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	double StartTime = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	double EndTime = 0.0;

	/** Where on the planet: latitude, longitude in degrees (planet frame, pole = the rig's pole axis). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FVector2D Site = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	int32 Seed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	EPlanetWeatherPhase Phase = EPlanetWeatherPhase::Forecast;

	/** Current strength 0..1 (envelope x gusts). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	float Intensity = 0.f;

	/** Started by hand (not counted against MaxSimultaneousEvents). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	bool bForced = false;
};

/** What a forecast screen shows. */
USTRUCT(BlueprintType)
struct PLANETWEATHER_API FPlanetWeatherForecast
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FGuid Id;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	TObjectPtr<UPlanetWeatherEventDefinition> Definition = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FGameplayTag Kind;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	EPlanetWeatherPhase Phase = EPlanetWeatherPhase::Forecast;

	/** In-fiction hours before it starts (0 once running). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	float HoursUntilStart = 0.f;

	/** In-fiction hours before it is over. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	float HoursUntilEnd = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	float Intensity = 0.f;

	/** "Tempête magnétique dans 2 h", "Tempête magnétique en cours" (game texts PlanetWeather.Status.*). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FText StatusText;
};

/** A lightning strike. Direction is in the planet frame (X = longitude 0, Z = pole). */
USTRUCT(BlueprintType)
struct PLANETWEATHER_API FPlanetWeatherStrike
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FVector LocalDirection = FVector::UpVector;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	float Strength = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Weather")
	FGuid EventId;
};

/** What a save keeps of one event (times relative to the save moment). */
USTRUCT()
struct PLANETWEATHER_API FPlanetWeatherEventSave
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FGuid Id;

	UPROPERTY(SaveGame)
	TSoftObjectPtr<UPlanetWeatherEventDefinition> Definition;

	UPROPERTY(SaveGame)
	double StartIn = 0.0;

	UPROPERTY(SaveGame)
	double EndIn = 0.0;

	UPROPERTY(SaveGame)
	double ForecastAgo = 0.0;

	UPROPERTY(SaveGame)
	FVector2D Site = FVector2D::ZeroVector;

	UPROPERTY(SaveGame)
	int32 Seed = 0;

	UPROPERTY(SaveGame)
	uint8 Phase = 0;

	UPROPERTY(SaveGame)
	bool bForced = false;
};

USTRUCT()
struct PLANETWEATHER_API FPlanetWeatherSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FPlanetWeatherEventSave> Events;

	/** Definition path -> game seconds left before it may come again. */
	UPROPERTY(SaveGame)
	TMap<FString, double> CooldownsLeft;

	/** Game seconds before the next random forecast (-1 = not scheduled). */
	UPROPERTY(SaveGame)
	double NextRollIn = -1.0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlanetWeatherEventChanged, const FPlanetWeatherActiveEvent&, Event, EPlanetWeatherPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlanetWeatherStrike, const FPlanetWeatherStrike&, Strike);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlanetWeatherGlitch, float, Duration, float, Strength);

/**
 * The weather of the planet, for the whole game (survives level changes, saved as global record
 * "PlanetWeather").
 *
 * - Every few game hours (Project Settings > Game > Planet Weather) it picks an event among the
 *   definitions (weight, MinDay, cooldown), forecasts it, then plays it on the game clock:
 *   Forecast -> RampIn -> Peak -> RampOut -> Over. Each change is a delegate and a bus event
 *   (Event.Weather.*), with an optional announcement.
 * - Effect channels (PlanetWeather.Effect.*, 0..1): the sum over running events of their amount x
 *   strength. Anything reads them with GetEffect: the planet rig, the interference components,
 *   the bridges (creatures, lamps, radio, ambience, map).
 * - Lightning strikes and interference bursts are rolled from the Lightning / Interference
 *   channels (OnStrike / OnGlitch + Event.Weather.Strike / Glitch).
 *
 * Console: weather.list, weather.force <kind or asset name> [lead hours], weather.stop [now],
 * weather.strike, weather.glitch, weather.debug 0/1.
 */
UCLASS()
class PLANETWEATHER_API UPlanetWeatherSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public ISaveable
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

	static UPlanetWeatherSubsystem* Get(const UObject* WorldContextObject);

	// ---- Reading ----

	/** Effect channel now, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	float GetEffect(FGameplayTag Effect) const;

	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	TMap<FGameplayTag, float> GetEffects() const { return Effects; }

	/** Forecast and running events. */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	TArray<FPlanetWeatherActiveEvent> GetEvents() const { return Events; }

	/** Forecast and running events, ready for a screen, soonest first. */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	TArray<FPlanetWeatherForecast> GetForecasts() const;

	/** One line for a status screen ("Ciel calme" when nothing is coming). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	FText GetStatusText() const;

	/** Strength 0..1 of an event (0 if unknown or not running). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	float GetEventIntensity(FGuid EventId) const;

	/** True while an event of this kind (or a child kind) runs (forecast not counted). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	bool IsKindRunning(FGameplayTag Kind) const;

	/** Every definition known (settings + forced ones). */
	TArray<UPlanetWeatherEventDefinition*> GetDefinitions() const { return ObjectPtrDecay(Definitions); }

	/** Game seconds before the next random forecast (negative = not scheduled yet). */
	double GetSecondsToNextRoll() const { return NextRollTime < 0.0 ? -1.0 : NextRollTime - Now(); }

	/** The running event that raises Effect the most right now, or false. */
	bool GetStrongestEventFor(FGameplayTag Effect, FPlanetWeatherActiveEvent& OutEvent) const;

	/** Unit direction of a site (lat, long degrees) in the planet frame (Z = pole). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	static FVector SiteToLocalDirection(FVector2D LatLongDegrees);

	// ---- Control ----

	/** Forecasts Definition now; it starts in LeadHours (negative = its own random lead). Returns its id. */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	FGuid ForceEvent(UPlanetWeatherEventDefinition* Definition, float LeadHours = -1.f);

	/** Same, by kind (first definition of Settings > Events with that kind, else any loaded one). */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	FGuid ForceEventOfKind(FGameplayTag Kind, float LeadHours = -1.f);

	/** Ends an event: fades out over a few minutes, or at once. */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void StopEvent(FGuid EventId, bool bImmediately = false);

	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void StopAll(bool bImmediately = false);

	/** Holds random weather (scripted scenes, tutorial). Running events go on. */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void SetRandomPaused(FName Reason, bool bPaused);

	/** A strike now (debug, scripted scenes). Uses the strongest storm, else a random place. */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void TriggerStrike(float Strength = 1.f);

	/** An interference burst now. */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void TriggerGlitch(float Strength = 1.f, float Duration = -1.f);

	/** New game: no weather, first forecast after Settings > FirstEventAfterHours. */
	UFUNCTION(BlueprintCallable, Category = "Planet Weather")
	void ResetWeather();

	// ---- Events ----

	UPROPERTY(BlueprintAssignable, Category = "Planet Weather")
	FOnPlanetWeatherEventChanged OnEventChanged;

	UPROPERTY(BlueprintAssignable, Category = "Planet Weather")
	FOnPlanetWeatherStrike OnStrike;

	UPROPERTY(BlueprintAssignable, Category = "Planet Weather")
	FOnPlanetWeatherGlitch OnGlitch;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Debug overlay (weather.debug). */
	static bool bDebugDraw;

private:
	double Now() const;
	double HoursToSeconds(float Hours) const;
	void LoadDefinitions();
	void TryRoll(double Time);
	UPlanetWeatherEventDefinition* PickDefinition() const;
	FGuid AddEvent(UPlanetWeatherEventDefinition* Definition, double Time, float LeadHours, bool bForced);
	void UpdateEvents(double Time);
	void NotifyPhase(const FPlanetWeatherActiveEvent& Event);
	void RecomputeEffects();
	void RollStrikesAndGlitches(float DeltaTime);
	void Publish(const FGameplayTag& Tag, const FPlanetWeatherActiveEvent* Event, float Magnitude, FName Name = NAME_None) const;
	void Announce(const TSoftObjectPtr<USoundBase>& Sound);
	UFUNCTION()
	void HandleClockRebased(double Delta);
	FPlanetWeatherForecast MakeForecast(const FPlanetWeatherActiveEvent& Event, double Time) const;

	UPROPERTY()
	TArray<FPlanetWeatherActiveEvent> Events;

	/** Loaded from settings (kept alive). */
	UPROPERTY()
	TArray<TObjectPtr<UPlanetWeatherEventDefinition>> Definitions;

	/** Announcements being played (kept alive while the bus hands them around). */
	UPROPERTY()
	TArray<TObjectPtr<USoundBase>> LoadedSounds;

	TMap<FGameplayTag, float> Effects;
	/** Definition -> game time from which it may come again. */
	TMap<TObjectPtr<UPlanetWeatherEventDefinition>, double> CooldownUntil;
	TSet<FName> RandomPauseReasons;
	double NextRollTime = -1.0;
	float StrikeTimer = 0.f;
	float GlitchTimer = 0.f;
	FRandomStream Rng;
	bool bClockBound = false;
};
