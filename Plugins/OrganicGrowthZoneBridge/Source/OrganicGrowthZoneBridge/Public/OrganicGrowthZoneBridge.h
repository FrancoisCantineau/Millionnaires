#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthZoneBridge.generated.h"

class UOrganicGrowthSubsystem;

/** One resource the growth spoils. */
USTRUCT(BlueprintType)
struct ORGANICGROWTHZONEBRIDGE_API FGrowthSpoilRule
{
	GENERATED_BODY()

	/** Resource (children included in the zone's stocks: Resource.Food reaches Resource.Food.Fresh). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Units lost per game hour in a fully consumed zone (scaled by the zone's level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0"))
	float UnitsPerHourAtFull = 1.f;
};

/** Project Settings > Game > Organic Growth: Zone Resources. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Organic Growth: Zone Resources"))
class ORGANICGROWTHZONEBRIDGE_API UOrganicGrowthZoneSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UOrganicGrowthZoneSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Stocks start spoiling from this stage. */
	UPROPERTY(Config, EditAnywhere, Category = "Spoiling")
	EGrowthStage SpoilFromStage = EGrowthStage::Creeping;

	UPROPERTY(Config, EditAnywhere, Category = "Spoiling", meta = (TitleProperty = "Resource"))
	TArray<FGrowthSpoilRule> SpoilRules;

	/** Danger added to a zone at level 1 (scaled by the level; zone danger goes -1..1). */
	UPROPERTY(Config, EditAnywhere, Category = "Danger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DangerAtFull = 0.6f;
};

/**
 * PROJECT GLUE between OrganicGrowth and ZoneResources: stocks of an infested zone spoil every
 * growth step (SpoilRules, scaled by the level), and its danger rises with the level (danger
 * modifier "Growth", read by the Dispatch and anything that weighs zones).
 * Disable this plugin and stocks ignore the growth.
 */
UCLASS()
class ORGANICGROWTHZONEBRIDGE_API UOrganicGrowthZoneBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static const FName DangerSource;

private:
	UFUNCTION()
	void HandleGrowthStepped(float GameHours);

	UFUNCTION()
	void HandleGrowthChanged();

	void RefreshDanger();

	TWeakObjectPtr<UOrganicGrowthSubsystem> Growth;
	/** Areas given a danger modifier. */
	TSet<FGameplayTag> ShownAreas;
};
