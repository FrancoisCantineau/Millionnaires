#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CreatureTypes.h"
#include "CreatureArchetype.generated.h"

class UCreatureBehavior;

/**
 * Everything that makes a kind of creature: senses, speeds, attack, sounds and its behaviours.
 * Behaviours are instanced objects edited inline: add, remove, reorder and tune them here; each
 * creature gets its own copy at spawn. A new behaviour = a new UCreatureBehavior subclass (C++
 * or Blueprint), no change to the brain.
 *
 * The brain runs, every think, the behaviour with the best score (see UCreatureBehavior).
 */
UCLASS(BlueprintType)
class CREATUREAI_API UCreatureArchetype : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creature")
	FText DisplayName;

	/** Creature.Archetype.* tag, sent with every threat event. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creature", meta = (Categories = "Creature.Archetype"))
	FGameplayTag ArchetypeTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creature")
	FCreatureSenses Senses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creature")
	FCreatureSpeeds Speeds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creature")
	FCreatureAttack Attack;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creature")
	FCreatureSounds Sounds;

	/** Seconds between two thinks (perception update and behaviour choice). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Brain", meta = (ClampMin = "0.02"))
	float ThinkInterval = 0.1f;

	/** Bonus kept by the running behaviour (x score), so the brain does not dither. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Brain", meta = (ClampMin = "1.0"))
	float CurrentBehaviorStickiness = 1.15f;

	/** Seconds between two re-rolls of each behaviour's mood (score jitter). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Brain", meta = (ClampMin = "1.0"))
	float MoodPeriod = 12.0f;

	/** The creature ignores a target outside its territory (if it has one) by more than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Brain")
	bool bTerritorial = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Brain", meta = (ClampMin = "0.0", EditCondition = "bTerritorial"))
	float TerritoryLeash = 300.0f;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Behaviors")
	TArray<TObjectPtr<UCreatureBehavior>> Behaviors;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("CreatureArchetype"), GetFName());
	}
};
