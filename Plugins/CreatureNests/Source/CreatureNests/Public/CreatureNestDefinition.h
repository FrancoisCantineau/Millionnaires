#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CreatureNestDefinition.generated.h"

class ACreatureNestActor;
class APawn;
class UStaticMesh;

UENUM(BlueprintType)
enum class ECreatureNestStage : uint8
{
	/** Just laid: small, weak, barely felt. */
	Seed,
	/** Growing: weighs on its zone. */
	Growing,
	/** Full size: spreads, may spawn creatures, weighs most. */
	Mature,
	/** Gone (kept for one event, then removed). */
	Destroyed
};

/** One multiplier per damage kind (Nest.Damage.*): 2 = twice as hurt, 0 = immune. */
USTRUCT(BlueprintType)
struct CREATURENESTS_API FCreatureNestResistance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest", meta = (Categories = "Nest.Damage"))
	FGameplayTag DamageKind;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest", meta = (ClampMin = "0.0"))
	float Multiplier = 1.f;
};

/**
 * A kind of nest: how fast it grows, how it spreads, how tough it is against fire, explosives,
 * light or bullets, how much it weighs on its zone, what comes out of it.
 * Times are in-fiction hours on the game clock (GameplayCore), so a nest keeps growing while the
 * player is elsewhere, even when its level is not loaded.
 */
UCLASS(BlueprintType)
class CREATURENESTS_API UCreatureNestDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UCreatureNestDefinition();

	// ---- Identity ----

	/** Nest.Kind.* (declared by the game). Sites may accept only some kinds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (Categories = "Nest.Kind"))
	FGameplayTag Kind;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (MultiLine = true))
	FText Description;

	// ---- Growth ----

	/** Game hours from a fresh seed to a mature nest (at growth multiplier 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.1"))
	float GrowthHours = 18.f;

	/** Growth (0..1) at which a seed becomes a growing nest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "0.99"))
	float GrowingFrom = 0.2f;

	// ---- Health ----

	/** Hit points of a fresh seed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float MaxHealthSeed = 40.f;

	/** Hit points of a mature nest (in between: follows growth). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float MaxHealthMature = 300.f;

	/** Health (fraction of max) healed per game hour when left alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0.0"))
	float HealPerHour = 0.1f;

	/** Damage multiplier per damage kind. Kinds not listed use DefaultDamageMultiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (TitleProperty = "DamageKind"))
	TArray<FCreatureNestResistance> Resistances;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0.0"))
	float DefaultDamageMultiplier = 1.f;

	// ---- Light (read by a light bridge, e.g. CreatureNestsLightSenseBridge) ----

	/** Light (lux) from which the nest is hurt and stops thriving. 0 = light does nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light", meta = (ClampMin = "0.0"))
	float LightHarmLux = 0.6f;

	/** Light damage per real second at LightHarmLux (more light, more damage, up to x3). Before the Light multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light", meta = (ClampMin = "0.0"))
	float LightDamagePerSecond = 3.f;

	/** Growth multiplier while lit (0.25 = four times slower). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light", meta = (ClampMin = "0.0"))
	float LitGrowthMultiplier = 0.25f;

	// ---- Spread ----

	/** A mature nest tries to spread every [X, Y] game hours. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	FVector2D SpreadIntervalHours = FVector2D(6.f, 10.f);

	/** Chance that a try succeeds (a free place is still needed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SpreadChance = 0.6f;

	/** What it seeds (empty = the same kind). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	TSoftObjectPtr<UCreatureNestDefinition> SpreadAs;

	/** Chance the new nest stays in the same zone (otherwise a linked zone, see settings). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SameZoneChance = 0.5f;

	// ---- Pressure on the zone ----

	/** How much the nest weighs on its zone at each stage (bridges turn it into danger, drained stocks, aggression). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0"))
	float PressureSeed = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0"))
	float PressureGrowing = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0"))
	float PressureMature = 1.f;

	// ---- Look ----

	/** Actor a site spawns to show the nest (empty = ACreatureNestActor). Make a Blueprint child for FX and sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftClassPtr<ACreatureNestActor> NestActorClass;

	/** Mesh of the default nest actor (scaled with growth). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.01"))
	float ScaleSeed = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.01"))
	float ScaleMature = 1.f;

	/** Spawned where the nest dies (residue to loot, burnt husk...). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftClassPtr<AActor> RemainsClass;

	/** The player finds the nest within this distance (cm) when it is in sight. 0 = never by sight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0"))
	float DiscoverDistance = 1200.f;

	// ---- Creatures ----

	/** Creature that comes out of it (its AI controller is spawned if it has none). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures")
	TSoftClassPtr<APawn> SpawnClass;

	/** From this stage on, creatures come out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures")
	ECreatureNestStage SpawnFromStage = ECreatureNestStage::Mature;

	/** Creatures of this nest alive at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (ClampMin = "0"))
	int32 MaxAlive = 2;

	/** Real seconds between two creatures. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (ClampMin = "1.0"))
	float SpawnIntervalSeconds = 60.f;

	/** Creatures come out only while the player is within this distance (cm), and out of sight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (ClampMin = "0.0"))
	float SpawnPlayerDistance = 3000.f;

	/** When hurt, this many defenders come out at once (even in sight), within MaxAlive. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (ClampMin = "0"))
	int32 DefendersWhenHurt = 1;

	/** Real seconds between two defender bursts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creatures", meta = (ClampMin = "0.0"))
	float DefenderCooldownSeconds = 30.f;

	// ---- Helpers ----

	UFUNCTION(BlueprintPure, Category = "Nest")
	float GetDamageMultiplier(FGameplayTag DamageKind) const;

	UFUNCTION(BlueprintPure, Category = "Nest")
	float GetMaxHealth(float Growth01) const;

	UFUNCTION(BlueprintPure, Category = "Nest")
	float GetPressure(ECreatureNestStage Stage) const;

	UFUNCTION(BlueprintPure, Category = "Nest")
	ECreatureNestStage GetStageForGrowth(float Growth01) const;

	UFUNCTION(BlueprintPure, Category = "Nest")
	FText GetDisplayNameOrDefault() const;
};
