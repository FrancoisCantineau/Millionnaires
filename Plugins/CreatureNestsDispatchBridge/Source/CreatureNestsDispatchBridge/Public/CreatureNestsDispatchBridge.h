#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "CreatureNestsDispatchBridge.generated.h"

class UCreatureNestSubsystem;
class UDispatchMissionDefinition;
class UDispatchSubsystem;
struct FCreatureNestState;

/**
 * Nests -> Dispatch (the crew feels the infestation, and can fight it):
 *  - a nest that grows, matures or spreads where a team is out costs that team some success
 *    chance and stress, with a radio line;
 *  - a team coming back from a zone (any mission, any outcome) reports its nests: they become
 *    known (maps, offers), with a radio line;
 *  - a zone whose known nests weigh PurgeOfferPressure or more gets a purge offer (PurgeMission,
 *    aimed at that zone); a successful purge burns up to PurgeMaxNests nests there; offers of
 *    zones that are clean again are withdrawn;
 *  - discoveries, spreads into new zones and destroyed nests are written on the dispatch log.
 * Lines: game texts CreatureNestsDispatch.Log.* and CreatureNestsDispatch.Radio.Grew.1.. /
 * Radio.Report.1.. ({Agent}, {Zone}, {Count}); English defaults.
 * Tuning in DefaultGame.ini, section [/Script/CreatureNestsDispatchBridge.CreatureNestsDispatchBridge].
 */
UCLASS(Config = Game)
class CREATURENESTSDISPATCHBRIDGE_API UCreatureNestsDispatchBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Mission offered to clean a zone (its own target zone is ignored). Empty = no purge offers. */
	UPROPERTY(Config)
	TSoftObjectPtr<UDispatchMissionDefinition> PurgeMission;

	/** Known pressure of a zone from which a purge is offered (a mature nest = 1). */
	UPROPERTY(Config)
	float PurgeOfferPressure = 0.9f;

	/** Dispatch seconds before a purge is offered again (offer expired or declined, mission failed). */
	UPROPERTY(Config)
	float PurgeRetrySeconds = 90.f;

	/** Abstract damage (Nest.Damage.Purge) dealt to each nest of the zone by a successful purge. */
	UPROPERTY(Config)
	float PurgeDamage = 400.f;

	/** Nests a purge goes for (the biggest first). */
	UPROPERTY(Config)
	int32 PurgeMaxNests = 2;

	/** Success chance lost by a team out where a nest grows, per point of that nest's pressure. */
	UPROPERTY(Config)
	float SuccessPenaltyPerPressure = 0.05f;

	/** Stress gained by each agent of that team, per point of pressure. */
	UPROPERTY(Config)
	float StressPerPressure = 0.04f;

	/** Teams back from a zone make its nests known. */
	UPROPERTY(Config)
	bool bTeamsReportNests = true;

	/** Discoveries, spreads and destroyed nests on the dispatch log. */
	UPROPERTY(Config)
	bool bLogNests = true;

private:
	void HandleNestChanged(const FCreatureNestState& Nest, const FGameplayTag& EventTag);

	UFUNCTION()
	void HandleMissionFinished(const FDispatchMissionReport& Report);

	UFUNCTION()
	void HandleDispatchRestored();

	void HitTeamsOut(UDispatchSubsystem& Dispatch, const FCreatureNestState& Nest);
	void RefreshPurgeOffers();
	void LogZone(const TCHAR* Key, const FText& Default, const FGameplayTag& Zone, int32 Count = 0);
	bool IsPurge(const TSoftObjectPtr<UDispatchMissionDefinition>& Definition) const;
	static bool ZonesOverlap(const FGameplayTag& A, const FGameplayTag& B);

	TWeakObjectPtr<UCreatureNestSubsystem> BoundNests;
	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;
	FDelegateHandle NestHandle;
	FDelegateHandle RestoredHandle;
	/** Zone + log key -> real time of the last line (bursts of discoveries say it once). */
	TMap<FString, double> LastLogTime;
	/** Zone -> Dispatch time from which its purge can be offered again. */
	TMap<FGameplayTag, double> NextOfferTime;
	FTimerHandle RefreshTimer;
	bool bRefreshing = false;
};
