#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "HydroponicsDispatchBridge.generated.h"

class UDispatchMissionDefinition;
class UDispatchSubsystem;
class UHydroponicsSubsystem;

/** Project Settings > Game > Hydroponics: Dispatch. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Hydroponics: Dispatch"))
class HYDROPONICSDISPATCHBRIDGE_API UHydroponicsDispatchSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Offered while a known farm is stopped and has power. Its own target zone is ignored. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	TSoftObjectPtr<UDispatchMissionDefinition> RestartMission;

	/** Offered while a running farm needs hands (see below). */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	TSoftObjectPtr<UDispatchMissionDefinition> TendMission;

	/** Offered while ripe crops wait: an ordinary haul (Haul Resource) sent to the farm. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	TSoftObjectPtr<UDispatchMissionDefinition> HarvestMission;

	/** Ripe units worth the trip. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions", meta = (ClampMin = "0.1"))
	float HarvestFromUnits = 4.f;

	UPROPERTY(Config, EditAnywhere, Category = "Missions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TendBelowNutrients01 = 0.35f;

	UPROPERTY(Config, EditAnywhere, Category = "Missions", meta = (ClampMin = "1"))
	int32 TendFromDeadBeds = 2;

	/** What else grows there: a team pulls it out before it kills the crops. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TendFromInfestation01 = 0.4f;

	/** Dispatch seconds before an offer comes back (expired, declined, failed). */
	UPROPERTY(Config, EditAnywhere, Category = "Missions", meta = (ClampMin = "0.0"))
	float RetrySeconds = 180.f;

	/** Taken from the stores of the crew to feed the crops. */
	UPROPERTY(Config, EditAnywhere, Category = "Compost")
	FGameplayTag CompostResource;

	/** Compost units a team carries there, if the stores have them. */
	UPROPERTY(Config, EditAnywhere, Category = "Compost", meta = (ClampMin = "0.0"))
	float CompostPerMission = 4.f;

	/** Compost units a team always finds on site (dead leaves, an old bag). */
	UPROPERTY(Config, EditAnywhere, Category = "Compost", meta = (ClampMin = "0.0"))
	float CompostOnSite = 1.5f;
};

/**
 * PROJECT GLUE between Hydroponics and Dispatch: the crew can restart a known farm, tend it (dead beds
 * cleared, crops fed with the compost of the stores) and pick what is ripe before it withers.
 * Lines: game texts HydroponicsDispatch.Log.Restarted / .Tended / .NoPower ({Zone}).
 * Disable this plugin: only the player looks after the farms.
 */
UCLASS()
class HYDROPONICSDISPATCHBRIDGE_API UHydroponicsDispatchBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleMissionFinished(const FDispatchMissionReport& Report);

	UFUNCTION()
	void HandleDispatchRestored();

	/** Offers what is needed, withdraws what no longer is. */
	void RefreshOffers();
	void RefreshOffer(const TSoftObjectPtr<UDispatchMissionDefinition>& Mission, const FGameplayTag& Zone, bool bNeeded);
	bool NeedsHands(const FGameplayTag& Zone) const;

	TWeakObjectPtr<UHydroponicsSubsystem> Farms;
	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;
	/** Mission + zone -> Dispatch time from which it can be offered again. */
	TMap<FString, double> NextOfferTime;
	FTimerHandle RefreshTimer;
};
