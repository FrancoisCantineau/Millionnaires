#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "PlanetWeatherEventDefinition.generated.h"

class UCurveFloat;
class USoundBase;
class AActor;

/** One effect channel raised by an event, at full strength. */
USTRUCT(BlueprintType)
struct PLANETWEATHER_API FPlanetWeatherEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (Categories = "PlanetWeather.Effect"))
	FGameplayTag Effect;

	/** Value at the peak (0..1). The event's envelope scales it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Amount = 1.f;
};

/**
 * One kind of weather event (a magnetic storm, an eclipse...). Forecast ahead, then ramps in,
 * peaks and ramps out on the game clock. While it runs it raises effect channels that other
 * systems read (UPlanetWeatherSubsystem::GetEffect) and tells the planet rig how to look.
 *
 * Durations are in-fiction hours (game clock): with a 30 min game day, 1 hour = 75 real seconds.
 */
UCLASS(BlueprintType)
class PLANETWEATHER_API UPlanetWeatherEventDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** PlanetWeather.Kind.* : what bridges and rules match on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event", meta = (Categories = "PlanetWeather.Kind"))
	FGameplayTag Kind;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Display")
	FText DisplayName;

	/** What the crew is told (forecast screen, map): what it does to the ship. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Display", meta = (MultiLine = true))
	FText Description;

	// ---- Picking ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Random", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Not picked before this game day (harder weather later). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Random", meta = (ClampMin = "1"))
	int32 MinDay = 1;

	/** Game hours after its end before it can come again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Random", meta = (ClampMin = "0.0"))
	float CooldownHours = 12.f;

	/** False = only started by hand (ForceEvent, weather.force, a quest). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Random")
	bool bRandom = true;

	// ---- Timing (game hours) ----

	/** How long before it starts the crew knows (random in [X, Y]). 0 = no warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Timing")
	FVector2D ForecastLeadHours = FVector2D(1.f, 2.f);

	/** How long it lasts, ramps included (random in [X, Y]). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Timing")
	FVector2D DurationHours = FVector2D(2.f, 4.f);

	/** Share of the duration spent growing, then fading (default envelope). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Timing", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float RampInFraction = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Timing", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float RampOutFraction = 0.3f;

	/** Optional strength over the event (X 0..1 = start..end, Y 0..1). Replaces the ramps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Timing")
	TObjectPtr<UCurveFloat> Envelope = nullptr;

	/** Slow random gusts: 0 = steady, 0.5 = strength wavers between 50 % and 100 %. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Gustiness = 0.25f;

	// ---- Effects ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Effects", meta = (TitleProperty = "Effect"))
	TArray<FPlanetWeatherEffect> Effects;

	/** Real seconds between two strikes at full Lightning effect (random in [X, Y]); slower when weaker. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Effects")
	FVector2D StrikeIntervalSeconds = FVector2D(2.f, 9.f);

	/** Real seconds between two interference bursts at full Interference effect (random in [X, Y]). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Effects")
	FVector2D GlitchIntervalSeconds = FVector2D(6.f, 20.f);

	// ---- Look (read by the planet rig) ----

	/** Storm clouds, or the veil colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look")
	FLinearColor Tint = FLinearColor(1.f, 0.96f, 0.88f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look")
	FLinearColor AuroraColor = FLinearColor(0.35f, 1.f, 0.55f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look")
	FLinearColor LightningColor = FLinearColor(0.75f, 0.85f, 1.f, 1.f);

	/** Where on the planet it happens: latitude range in degrees (the site is random inside). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look")
	FVector2D SiteLatitude = FVector2D(-55.f, 55.f);

	/** Radius of the storm head, degrees of arc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look", meta = (ClampMin = "1.0", ClampMax = "90.0"))
	float StormSizeDegrees = 20.f;

	/** 0 = a round storm, 1 = its tail wraps the whole latitude band (Saturn's great white spots). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BandWrap = 0.3f;

	/** Width of that band, degrees of latitude. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look", meta = (ClampMin = "1.0", ClampMax = "45.0"))
	float BandWidthDegrees = 8.f;

	/** Optional actor spawned on the planet rig while the event runs (a Niagara effect, a Blueprint...).
	 *  It reads the strength from UPlanetWeatherSubsystem::GetEventIntensity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Look")
	TSoftClassPtr<AActor> VisualActorClass;

	// ---- Announcements (Event.Intercom.Broadcast, Payload = sound) ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Announcements")
	TSoftObjectPtr<USoundBase> ForecastAnnouncement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Announcements")
	TSoftObjectPtr<USoundBase> StartAnnouncement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event|Announcements")
	TSoftObjectPtr<USoundBase> EndAnnouncement;

	/** Amount of Effect at full strength (0 if the event does not raise it). */
	UFUNCTION(BlueprintPure, Category = "Planet Weather")
	float GetEffectAmount(FGameplayTag Effect) const;

	/** Strength 0..1 at T01 (0 = start, 1 = end), before gusts. */
	float EvaluateEnvelope(float T01) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("PlanetWeatherEvent"), GetFName());
	}
};
