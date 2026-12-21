#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "OrganicGrowthTypes.generated.h"

/** How far the growth has taken an area. Each stage starts at a level (Project Settings > Organic Growth). */
UENUM(BlueprintType)
enum class EGrowthStage : uint8
{
	/** Nothing. */
	None,
	/** Stains, a smell, dust that moves by itself. Nothing in the way. */
	Spores,
	/** Veins on walls and floors, first strands across corners. */
	Creeping,
	/** Doorways close, equipment chokes, weak panels give way. */
	Overgrown,
	/** The area belongs to the growth. */
	Consumed
};

/** Level (0..1) at which each stage starts. */
USTRUCT(BlueprintType)
struct ORGANICGROWTH_API FGrowthStageThresholds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Spores = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Creeping = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Overgrown = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Consumed = 0.8f;

	/** Level at which Stage starts (0 for None). */
	float GetThreshold(EGrowthStage Stage) const;

	/** Stage reached at Level. */
	EGrowthStage GetStage(float Level) const;
};

/** One area of the level as the designer describes it (Project Settings > Organic Growth > Areas). */
USTRUCT(BlueprintType)
struct ORGANICGROWTH_API FGrowthAreaConfig
{
	GENERATED_BODY()

	/** The area (a zone tag: Zone.Quarter.Deck2). Areas are found by exact tag, then by parent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FGameplayTag Area;

	/** Areas the growth can spread to. Links work both ways (no need to list them twice). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FGameplayTagContainer Neighbours;

	/** Speed of the growth here (damp, dark rooms grow faster; cold, bright ones slower). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0"))
	float RateMultiplier = 1.f;

	/** Highest level the growth can reach here (0.6 = never past Overgrown). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxLevel = 1.f;

	/** Level at the start of a new game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartLevel = 0.f;
};

/** A heart that exists from the start of the game, even while its level is not loaded. */
USTRUCT(BlueprintType)
struct ORGANICGROWTH_API FGrowthHeartSeed
{
	GENERATED_BODY()

	/** Same id as the Growth Heart actor placed in the level (its Heart Id). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FName HeartId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth")
	FGameplayTag Area;
};

/** Live state of one area, for UIs and bridges. */
USTRUCT(BlueprintType)
struct ORGANICGROWTH_API FGrowthAreaState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	FGameplayTag Area;

	/** 0 = clean, 1 = fully consumed. */
	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	float Level = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	EGrowthStage Stage = EGrowthStage::None;

	/** Living hearts in this area. */
	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	int32 LivingHearts = 0;

	/** Burnt recently: does not grow until this many game seconds have passed. 0 = not scorched. */
	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	double ScorchedSecondsLeft = 0.0;

	/** Growth speed right now, multipliers included (level per game hour, negative = withering). */
	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	float LevelPerHour = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Growth")
	FGameplayTagContainer Neighbours;
};

// ---- Save ------------------------------------------------------------------------------------

USTRUCT()
struct ORGANICGROWTH_API FGrowthAreaSaveRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FGameplayTag Area;

	UPROPERTY(SaveGame)
	float Level = 0.f;

	/** Game seconds of scorch left at save time. */
	UPROPERTY(SaveGame)
	double ScorchedSecondsLeft = 0.0;
};

USTRUCT()
struct ORGANICGROWTH_API FGrowthHeartSaveRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName HeartId;

	UPROPERTY(SaveGame)
	FGameplayTag Area;

	UPROPERTY(SaveGame)
	bool bDestroyed = false;
};

USTRUCT()
struct ORGANICGROWTH_API FGrowthClearedSaveRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName ObjectId;

	/** Game seconds since it was cleared, at save time. */
	UPROPERTY(SaveGame)
	double AgeSeconds = 0.0;

	/** Game seconds it stays away in total. */
	UPROPERTY(SaveGame)
	double RegrowAfterSeconds = 0.0;
};

/** Global save record "OrganicGrowth". */
USTRUCT()
struct ORGANICGROWTH_API FGrowthSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FGrowthAreaSaveRecord> Areas;

	UPROPERTY(SaveGame)
	TArray<FGrowthHeartSaveRecord> Hearts;

	UPROPERTY(SaveGame)
	TArray<FGrowthClearedSaveRecord> Cleared;

	UPROPERTY(SaveGame)
	TArray<FName> OpenedBreaches;
};
