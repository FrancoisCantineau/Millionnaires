#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherDispatchBridge.generated.h"

class UDispatchSubsystem;
struct FDispatchActiveMission;

/**
 * Weather -> Dispatch:
 *  - forecasts and starts are written on the dispatch log (system lines);
 *  - each team out while an event that brings Interference, Agitation or Debris runs (or sent out
 *    during it) hears static on the channel once, loses some success chance and gains some stress,
 *    in proportion to the event's strongest of those three channels.
 * Lines: game texts PlanetWeather.Dispatch.Static.1, .2... ({Agent}, {Event}); English default.
 * Tuning in DefaultGame.ini, section [/Script/PlanetWeatherDispatchBridge.PlanetWeatherDispatchBridge].
 */
UCLASS(Config = Game)
class PLANETWEATHERDISPATCHBRIDGE_API UPlanetWeatherDispatchBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Success chance lost by a team at an event with a full channel. */
	UPROPERTY(Config)
	float MaxSuccessPenalty = 0.15f;

	/** Stress gained by each agent of the team. */
	UPROPERTY(Config)
	float MaxStress = 0.1f;

	UPROPERTY(Config)
	bool bLogForecasts = true;

private:
	UFUNCTION()
	void HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase);

	UFUNCTION()
	void HandleOfferAccepted(const FGuid& OfferId, const FGuid& MissionId);

	/** Hits one team with one weather event (once). */
	void HitMission(UDispatchSubsystem& Dispatch, const FDispatchActiveMission& Mission, const FPlanetWeatherActiveEvent& Event, float Amount);
	static float GetRadioAmount(const FPlanetWeatherActiveEvent& Event);

	TWeakObjectPtr<UPlanetWeatherSubsystem> Weather;
	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;
	/** Mission -> weather events it already suffered. */
	TMap<FGuid, TSet<FGuid>> Hits;
};
