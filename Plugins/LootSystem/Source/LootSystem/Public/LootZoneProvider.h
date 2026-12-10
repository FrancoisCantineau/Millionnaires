#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "LootZoneProvider.generated.h"

class AActor;
class UItemDefinition;

/** One item a zone can offer to a container, with its relative weight. */
USTRUCT(BlueprintType)
struct LOOTSYSTEM_API FLootCandidate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<UItemDefinition> Item = nullptr;

	/** Relative chance (5/3/2 works like 50/30/20). <= 0 = never picked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "1"))
	int32 MinQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "1"))
	int32 MaxQuantity = 1;
};

/** What a container asks when it is filled. */
USTRUCT(BlueprintType)
struct LOOTSYSTEM_API FLootQuery
{
	GENERATED_BODY()

	/** Zone of the container (hierarchical Zone.* tag). May be empty: the provider can resolve it from Location. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FGameplayTag Zone;

	/** What kind of container this is (Container.Locker, Container.Fridge, Container.Body...).
	 *  Lets the provider put food in fridges and tools in toolboxes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FGameplayTagContainer ContainerTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FVector Location = FVector::ZeroVector;

	/** The container being filled (may be null for a virtual roll). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<AActor> Container = nullptr;
};

UINTERFACE(MinimalAPI, Blueprintable)
class ULootZoneProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something that knows what can be found where (zones, stocks shared with other systems...).
 * Register one with ULootSubsystem::RegisterZoneProvider. Containers set to use the zone
 * distribution ask it when they are filled; without a provider they use their own loot table.
 *
 * Call order for one container: ResolveZone (only if the container has no zone set),
 * GetLootCandidates once, then ReserveLoot for every item actually rolled.
 */
class LOOTSYSTEM_API ILootZoneProvider
{
	GENERATED_BODY()

public:
	/** Zone at a world location (e.g. from zone volumes). Return an empty tag if unknown. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Loot|Zone Provider")
	FGameplayTag ResolveZone(const FLootQuery& Query);

	/** Fills OutCandidates with what this container could hold. Return false to let the
	 *  container fall back to its own loot table. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Loot|Zone Provider")
	bool GetLootCandidates(const FLootQuery& Query, TArray<FLootCandidate>& OutCandidates);

	/** The container is about to receive Quantity units of Item: take them from the zone stock.
	 *  Return how many units are really granted (0..Quantity). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Loot|Zone Provider")
	int32 ReserveLoot(const FLootQuery& Query, UItemDefinition* Item, int32 Quantity);
};
