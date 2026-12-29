#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HydroponicsGrowthBridge.generated.h"

class AActor;
class UHydroponicsSubsystem;
class UOrganicGrowthSubsystem;

/** Project Settings > Game > Hydroponics: Growth. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Hydroponics: Growth"))
class HYDROPONICSGROWTHBRIDGE_API UHydroponicsGrowthSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Growth pulled out with each dead bed. */
	UPROPERTY(Config, EditAnywhere, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropPerBedCleared = 0.03f;

	/** Growth pulled out by a team that tends the whole farm. */
	UPROPERTY(Config, EditAnywhere, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropPerTending = 0.3f;

	/** Game hours before it grows again there. */
	UPROPERTY(Config, EditAnywhere, Category = "Growth", meta = (ClampMin = "0.0"))
	float HoldHours = 6.f;
};

/**
 * PROJECT GLUE between Hydroponics and OrganicGrowth: the level of the growth in the zone of a farm is
 * its infestation. Burn it, kill its heart, and the crops grow again. Hands in the beds
 * pull some of it out.
 * Disable this plugin and nothing invades the beds.
 */
UCLASS()
class HYDROPONICSGROWTHBRIDGE_API UHydroponicsGrowthBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleGrowthChanged();

	void HandleWeeded(FGameplayTag Zone, int32 BedsCleared, bool bWholeFarm, AActor* Worker);

	TWeakObjectPtr<UOrganicGrowthSubsystem> Growth;
	TWeakObjectPtr<UHydroponicsSubsystem> Farms;
	FDelegateHandle WeededHandle;
};
