#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "CreatureNestsSettings.generated.h"

class UCreatureNestDefinition;

/** Nests already there when a new game starts (abstract: placed on a site when its level loads). */
USTRUCT(BlueprintType)
struct CREATURENESTS_API FCreatureNestStart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests")
	TSoftObjectPtr<UCreatureNestDefinition> Definition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests")
	FGameplayTag Zone;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Growth at start, 0..1 (1 = mature). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Growth = 0.5f;

	/** Known from the start (shown on maps, offered to the Dispatch...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests")
	bool bKnown = false;
};

/** Two zones a nest can spread between (both ways). */
USTRUCT(BlueprintType)
struct CREATURENESTS_API FCreatureNestZoneLink
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests")
	FGameplayTag A;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nests")
	FGameplayTag B;
};

/** Project Settings > Game > Creature Nests. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Creature Nests"))
class CREATURENESTS_API UCreatureNestsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Growth and spread on. Off = nests stay as they are (they can still be hurt). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation")
	bool bEnabled = true;

	/** Every nest kind of the game (console, saves, spreading). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation")
	TArray<TSoftObjectPtr<UCreatureNestDefinition>> Definitions;

	/** Nests of a new game. */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation")
	TArray<FCreatureNestStart> StartingNests;

	/** Where nests can spread between zones (a zone also reaches its child zones). */
	UPROPERTY(Config, EditAnywhere, Category = "Spread")
	TArray<FCreatureNestZoneLink> ZoneLinks;

	/** Nests in one zone at most (counting child zones). */
	UPROPERTY(Config, EditAnywhere, Category = "Spread", meta = (ClampMin = "1"))
	int32 MaxNestsPerZone = 3;

	/** Nests in the whole game at most. */
	UPROPERTY(Config, EditAnywhere, Category = "Spread", meta = (ClampMin = "1"))
	int32 MaxNests = 24;

	/** Every nest grows this much faster (difficulty). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float GlobalGrowthMultiplier = 1.f;

	/** Event.Nest.Damaged is published at most once per this many real seconds per nest (fire ticks often). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.0"))
	float DamagedEventInterval = 0.5f;

	/** Real seconds between two checks of a nest actor (spawning, discovery). */
	UPROPERTY(Config, EditAnywhere, Category = "Simulation", meta = (ClampMin = "0.05"))
	float ActorThinkInterval = 0.5f;
};
