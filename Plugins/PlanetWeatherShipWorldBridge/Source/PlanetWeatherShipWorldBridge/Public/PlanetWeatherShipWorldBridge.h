#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherShipWorldBridge.generated.h"

class UIncidentDefinition;

/** A ship incident a weather event may cause. */
USTRUCT(BlueprintType)
struct PLANETWEATHERSHIPWORLDBRIDGE_API FPlanetWeatherIncidentRule
{
	GENERATED_BODY()

	/** Weather kind (child kinds match too). */
	UPROPERTY(EditAnywhere, Category = "Rule", meta = (Categories = "PlanetWeather.Kind"))
	FGameplayTag WeatherKind;

	UPROPERTY(EditAnywhere, Category = "Rule")
	TSoftObjectPtr<UIncidentDefinition> Incident;

	/** Chance per weather event (0..1). */
	UPROPERTY(EditAnywhere, Category = "Rule", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 0.5f;

	/** True = at the peak, false = as soon as it starts. */
	UPROPERTY(EditAnywhere, Category = "Rule")
	bool bAtPeak = true;

	/** Where (one picked at random). Empty = any zone of Project Settings > Ship World > Zones (none listed = the rule is skipped). */
	UPROPERTY(EditAnywhere, Category = "Rule", meta = (Categories = "Zone"))
	FGameplayTagContainer Zones;

	/** The incident goes away with the weather (else someone has to fix it). */
	UPROPERTY(EditAnywhere, Category = "Rule")
	bool bResolveWhenWeatherEnds = false;
};

/** Project Settings > Game > Planet Weather - Ship. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Planet Weather - Ship"))
class PLANETWEATHERSHIPWORLDBRIDGE_API UPlanetWeatherShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Interference bursts make ship lamps around the player sputter. */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps")
	bool bLampsReactToGlitches = true;

	/** Only lamps this close to the player (cm): the player must see it, the rest of the ship need not pay. */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps", meta = (ClampMin = "0.0"))
	float LampRadius = 3000.f;

	/** Chance per lamp and burst, times the burst strength. */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LampChance = 0.6f;

	/** Share of hit lamps that blink out for a moment instead of sputtering (strong bursts only). */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlinkOutShare = 0.25f;

	UPROPERTY(Config, EditAnywhere, Category = "Incidents", meta = (TitleProperty = "WeatherKind"))
	TArray<FPlanetWeatherIncidentRule> IncidentRules;
};

/**
 * Weather -> ship (both plugins enabled, nothing to place):
 *  - interference bursts (UPlanetWeatherSubsystem::OnGlitch) sputter / blink out the ALightBase lamps near the player;
 *  - weather events start incidents from IncidentRules (Project Settings > Game > Planet Weather - Ship).
 */
UCLASS()
class PLANETWEATHERSHIPWORLDBRIDGE_API UPlanetWeatherShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase);

	UFUNCTION()
	void HandleGlitch(float Duration, float Strength);

	void StartIncidents(const FPlanetWeatherActiveEvent& Event, bool bPeak);

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
	/** Weather event -> incidents it started that go away with it. */
	TMap<FGuid, TArray<FGuid>> IncidentsToResolve;
};
