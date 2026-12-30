#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ProvisionsTypes.h"
#include "ProvisionsSettings.generated.h"

/** Project Settings > Game > Provisions. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Provisions"))
class PROVISIONS_API UProvisionsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static const UProvisionsSettings* Get() { return GetDefault<UProvisionsSettings>(); }

	/** What is eaten, for dashboards (Resource.Food). */
	UPROPERTY(Config, EditAnywhere, Category = "Food")
	FGameplayTag FoodResource;

	UPROPERTY(Config, EditAnywhere, Category = "Spoiling", meta = (TitleProperty = "Resource"))
	TArray<FProvisionSpoilRule> SpoilRules;

	/** Zones that keep food cold as long as they have power. */
	UPROPERTY(Config, EditAnywhere, Category = "Spoiling")
	FGameplayTagContainer ColdZones;

	/** Zones where nothing spoils (food still growing). */
	UPROPERTY(Config, EditAnywhere, Category = "Spoiling")
	FGameplayTagContainer IgnoredZones;

	/** Game hours between two checks. */
	UPROPERTY(Config, EditAnywhere, Category = "Spoiling", meta = (ClampMin = "0.1"))
	float SpoilStepHours = 2.f;

	/** Share of a full ration given at each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Rations", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReducedPortion = 0.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Rations", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinimalPortion = 0.3f;

	/** Hunger (0..1) gained by a day without eating. Less for a short day, none for a full one. */
	UPROPERTY(Config, EditAnywhere, Category = "Hunger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HungerPerEmptyDay = 0.4f;

	/** Hunger lost by a day of full rations. */
	UPROPERTY(Config, EditAnywhere, Category = "Hunger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReliefPerFullDay = 0.5f;

	/** Eating at least this share of a full ration makes nobody hungrier. */
	UPROPERTY(Config, EditAnywhere, Category = "Hunger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnoughPortion = 0.95f;

	UPROPERTY(Config, EditAnywhere, Category = "Hunger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HungryFrom = 0.3f;

	UPROPERTY(Config, EditAnywhere, Category = "Hunger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StarvingFrom = 0.7f;
};
