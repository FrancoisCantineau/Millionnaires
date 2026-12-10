#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Math/RandomStream.h"
#include "LootZoneProvider.h"
#include "LootTable.generated.h"

class UItemDefinition;
class ULootTable;

/** One line of a loot table: an item, or a whole sub-table rolled in its place. */
USTRUCT(BlueprintType)
struct LOOTSYSTEM_API FLootTableEntry
{
	GENERATED_BODY()

	/** What this line gives. Ignored when SubTable is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<UItemDefinition> Item = nullptr;

	/** Rolled instead of Item ("one random medical item", "one random weapon part"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<ULootTable> SubTable = nullptr;

	/** Relative chance. 5/3/2 works like 50/30/20. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "1"))
	int32 MinQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "1"))
	int32 MaxQuantity = 1;

	/** If not empty, this line only exists in containers having one of these tags
	 *  (a medkit only in Container.Medical, a sandwich only in Container.Fridge...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FGameplayTagContainer OnlyInContainers;
};

/** An item and a quantity coming out of a roll. */
USTRUCT(BlueprintType)
struct LOOTSYSTEM_API FLootDrop
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<UItemDefinition> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	int32 Quantity = 0;
};

/**
 * What can be found in a kind of container. Author one per container family
 * (DA_Loot_CrewLocker, DA_Loot_Fridge, DA_Loot_PassengerLuggage...), share sub-tables
 * (DA_Loot_Medical, DA_Loot_Ammo...).
 *
 * A roll: the Guaranteed lines are always given, then between MinRolls and MaxRolls picks among
 * Entries by weight (EmptyWeight is the weight of "nothing" for each pick).
 */
UCLASS(BlueprintType)
class LOOTSYSTEM_API ULootTable : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	TArray<FLootTableEntry> Entries;

	/** Always given, every time the table is rolled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	TArray<FLootTableEntry> Guaranteed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0"))
	int32 MinRolls = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0"))
	int32 MaxRolls = 3;

	/** Weight of "nothing" for each pick: makes containers feel picked over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float EmptyWeight = 0.f;

	/** A line can only come out once per roll of this table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	bool bNoDuplicates = false;
};

/** Rolling helpers, usable from C++ and Blueprint. */
UCLASS()
class LOOTSYSTEM_API ULootLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Rolls Table for a container having ContainerTags. Seed < 0 = random. Drops of the same
	 *  item are merged. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	static TArray<FLootDrop> RollLootTable(const ULootTable* Table, FGameplayTagContainer ContainerTags, int32 Seed = -1);

	/** Picks Rolls times among Candidates (weights, quantities). Seed < 0 = random. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	static TArray<FLootDrop> RollCandidates(const TArray<FLootCandidate>& Candidates, int32 Rolls, float EmptyWeight = 0.f, int32 Seed = -1);

	/** Text like "Ration x2, Batterie" for prompts. Empty if Drops is empty. */
	UFUNCTION(BlueprintPure, Category = "Loot")
	static FText DescribeDrops(const TArray<FLootDrop>& Drops, int32 MaxShown = 3);

	// --- C++ versions with an explicit stream ---

	static void RollTable(const ULootTable* Table, const FGameplayTagContainer& ContainerTags, FRandomStream& Stream, TArray<FLootDrop>& OutDrops, int32 Depth = 0);
	static void RollCandidateList(const TArray<FLootCandidate>& Candidates, int32 Rolls, float EmptyWeight, FRandomStream& Stream, TArray<FLootDrop>& OutDrops);
	static void AddDrop(TArray<FLootDrop>& Drops, UItemDefinition* Item, int32 Quantity);
	static FRandomStream MakeStream(int32 Seed);
};
