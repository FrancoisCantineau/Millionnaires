#pragma once

#include "CoreMinimal.h"
#include "DeckMapTypes.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherDeckMapBridge.generated.h"

/** Project Settings > Game > Planet Weather - Map. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Planet Weather - Map"))
class PLANETWEATHERDECKMAPBRIDGE_API UPlanetWeatherDeckMapSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Where the weather pin stands (the control room, an observation deck). Unset = no pin. */
	UPROPERTY(Config, EditAnywhere, Category = "Map")
	FDeckMapAnchor PinAnchor;

	/** Zones open on the sky (windows, hull): they get a note and some danger during events. */
	UPROPERTY(Config, EditAnywhere, Category = "Map", meta = (Categories = "Zone"))
	FGameplayTagContainer ExposedZones;

	/** Danger tint of exposed zones at full Agitation / Debris / Darkness (the strongest). */
	UPROPERTY(Config, EditAnywhere, Category = "Map", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExposedDanger = 0.5f;
};

/**
 * Weather -> ship map: one pin per forecast or running event on PinAnchor ("Info" while forecast,
 * "Danger" while it runs; label = status, detail = description), and notes + danger on ExposedZones
 * while an event runs. Source name "Weather".
 */
UCLASS()
class PLANETWEATHERDECKMAPBRIDGE_API UPlanetWeatherDeckMapBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase);

	void Refresh();

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
	FTimerHandle RefreshTimer;
	TSet<FGameplayTag> ZonesSet;
};
