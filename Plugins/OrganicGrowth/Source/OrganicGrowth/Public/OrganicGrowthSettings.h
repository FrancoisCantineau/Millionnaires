#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthSettings.generated.h"

/**
 * Project Settings > Game > Organic Growth.
 *
 * Levels go from 0 (clean) to 1 (consumed). Rates are in level per game hour of the game clock
 * (GameplayCore), so they follow its day length, pauses and jumps.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Organic Growth"))
class ORGANICGROWTH_API UOrganicGrowthSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static const UOrganicGrowthSettings* Get() { return GetDefault<UOrganicGrowthSettings>(); }

	/** Off = the growth never moves on its own (console and scripts still work). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation")
	bool bEnabled = true;

	/** Game seconds between two growth steps. Smaller = smoother, a little more work. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "5.0"))
	float StepGameSeconds = 15.f;

	/** Level gained per game hour by an area with a living heart. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float GrowthPerHour = 0.018f;

	/** An area above this level feeds its neighbours. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SpreadThreshold = 0.45f;

	/** Level a neighbour gains per game hour from a fully consumed area (scaled down near the threshold). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float SpreadPerHour = 0.015f;

	/** Above this level an area keeps growing slowly on its own, even without a heart. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SelfSustainLevel = 0.5f;

	/** Speed of that self growth, as a fraction of GrowthPerHour. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float SelfSustainFactor = 0.25f;

	/** Level lost per game hour by an area with no heart, nothing coming from its neighbours and a
	 *  level under SelfSustainLevel. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float WitherPerHour = 0.01f;

	UPROPERTY(Config, EditAnywhere, Category = "Simulation")
	FGrowthStageThresholds Stages;

	/** Game hours a scorched area stays without growing (Scorch without a duration). */
	UPROPERTY(Config, EditAnywhere, Category = "Fighting back", meta = (ClampMin = "0.0"))
	float ScorchHours = 6.f;

	/** Level removed from its area when a heart dies. */
	UPROPERTY(Config, EditAnywhere, Category = "Fighting back", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HeartDeathLevelDrop = 0.3f;

	/** Level removed from its area when a growth object is burnt away (cutting removes nothing). */
	UPROPERTY(Config, EditAnywhere, Category = "Fighting back", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BurnClearLevelDrop = 0.03f;

	/** Game hours a cut obstruction stays away before growing back (if its area still has the stage). */
	UPROPERTY(Config, EditAnywhere, Category = "Fighting back", meta = (ClampMin = "0.0"))
	float CutRegrowHours = 4.f;

	/** Game hours a burnt obstruction stays away. */
	UPROPERTY(Config, EditAnywhere, Category = "Fighting back", meta = (ClampMin = "0.0"))
	float BurnRegrowHours = 12.f;

	/** The areas, their links and their speed. Areas named elsewhere (a heart, a seed, a bridge)
	 *  are added on the fly with default values. */
	UPROPERTY(Config, EditAnywhere, Category = "Areas", meta = (TitleProperty = "Area"))
	TArray<FGrowthAreaConfig> Areas;

	/** Hearts alive at the start of a new game, even in levels not loaded yet. */
	UPROPERTY(Config, EditAnywhere, Category = "Areas", meta = (TitleProperty = "HeartId"))
	TArray<FGrowthHeartSeed> StartingHearts;
};
