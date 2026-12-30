#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchShortcutsBridge.generated.h"

class UDispatchSubsystem;
class UShortcutSubsystem;

/**
 * PROJECT GLUE between ShipShortcuts and the Dispatch: the crew uses what the player opened.
 * - Every zone of the shortcut network gets a travel time multiplier: the round trip with what is open
 *   now over the usual one. Read by the Dispatch when a team sets off or turns home.
 * - A team that takes a shortcut says so on the radio.
 * - A team back from a successful mission points out a shortcut of that zone, if the player knew none of it.
 * Lines: game texts DispatchShortcuts.Radio.Way, DispatchShortcuts.Radio.Found, DispatchShortcuts.Log.Open.
 * Tuning in DefaultGame.ini, section [/Script/DispatchShortcutsBridge.DispatchShortcutsBridge].
 */
UCLASS(Config = Game)
class DISPATCHSHORTCUTSBRIDGE_API UDispatchShortcutsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** However many shortcuts are open, a trip keeps at least this part of its usual time. */
	UPROPERTY(Config)
	float MinTravelMultiplier = 0.35f;

	/** Chance that a successful team points out a shortcut nobody had spotted. */
	UPROPERTY(Config)
	float PointOutChance = 0.6f;

private:
	UFUNCTION()
	void Refresh();

	UFUNCTION()
	void HandleShortcutUnlocked(FGameplayTag ShortcutTag);

	UFUNCTION()
	void HandleMissionStateChanged(const FGuid& MissionId, EDispatchMissionState NewState);

	UFUNCTION()
	void HandleMissionFinished(const FDispatchMissionReport& Report);

	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;
	TWeakObjectPtr<UShortcutSubsystem> BoundShortcuts;
};
