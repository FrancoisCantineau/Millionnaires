#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "MetroTypes.h"
#include "DispatchMetroBridge.generated.h"

class UDispatchSubsystem;
class UMetroNetworkSubsystem;

/**
 * PROJECT GLUE between the metro network and the Dispatch:
 *  - every station reachable by an open route from HomeStation makes missions to its zone (and its
 *    sub-zones) travel faster, both ways (TravelTimeMultiplier); a cut line, a dark station or a
 *    broken train... and the teams walk again. Read when a team sets off or turns home;
 *  - a team setting off to a zone served by the metro says so on the radio;
 *  - the network's own announcements (station back, track cut, breakdown, branch open) are
 *    written on the dispatch log (not the arrivals).
 * Lines: game texts DispatchMetro.Radio.Ride ({Agent}, {Station}), DispatchMetro.Log ({Text}).
 * Tuning in DefaultGame.ini, section [/Script/DispatchMetroBridge.DispatchMetroBridge].
 */
UCLASS(Config = Game)
class DISPATCHMETROBRIDGE_API UDispatchMetroBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Station of the control room: routes start there. */
	UPROPERTY(Config)
	FName HomeStation;

	/** Travel time multiplier to a zone served by the metro (0.5 = twice as fast). */
	UPROPERTY(Config)
	float TravelTimeMultiplier = 0.5f;

	/** Write the network's announcements on the dispatch log. */
	UPROPERTY(Config)
	bool bLogAnnouncements = true;

private:
	UFUNCTION()
	void Refresh();

	UFUNCTION()
	void HandleAnnouncement(const FMetroAnnouncement& Announcement);

	UFUNCTION()
	void HandleMissionStateChanged(const FGuid& MissionId, EDispatchMissionState NewState);

	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;
	TWeakObjectPtr<UMetroNetworkSubsystem> BoundMetro;

	/** Zone -> station, of the zones served now. */
	TMap<FGameplayTag, FName> ServedZones;
};
