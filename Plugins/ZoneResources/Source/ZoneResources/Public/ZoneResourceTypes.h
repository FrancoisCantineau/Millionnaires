#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ZoneResourceTypes.generated.h"

class UZoneDefinition;

/**
 * One resource a zone starts with (authored in UZoneDefinition::Resources).
 * Amounts are abstract units chosen by the game: the ship counts food in rations, parts in crates...
 */
USTRUCT(BlueprintType)
struct ZONERESOURCES_API FZoneResourceStock
{
	GENERATED_BODY()

	/** What is stored here (Resource.Food, Resource.Medical...). Child tags are fine (Resource.Food.Fresh). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Units present at the start of a new game. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (ClampMin = "0.0"))
	float InitialAmount = 10.f;

	/** Cap for regeneration and additions. 0 = InitialAmount. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (ClampMin = "0.0"))
	float MaxAmount = 0.f;

	/** Units that come back per game day (hydroponics growing, a still-running vending machine...). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (ClampMin = "0.0"))
	float RegenPerDay = 0.f;

	float GetEffectiveMax() const { return MaxAmount > 0.f ? MaxAmount : InitialAmount; }
};

/** Live amount of one resource in one zone (runtime and save). */
USTRUCT(BlueprintType)
struct ZONERESOURCES_API FZoneResourceStockState
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	FGameplayTag Zone;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	FGameplayTag Resource;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	float Amount = 0.f;

	/** 0 = no cap. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	float MaxAmount = 0.f;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	float RegenPerDay = 0.f;
};

/** How FindZonesWithResource orders its results. */
UENUM(BlueprintType)
enum class EZoneResourceSort : uint8
{
	/** Lowest travel cost first: the logical first place to look. */
	Nearest,
	/** Most units first. */
	Richest,
	/** Lowest danger first. */
	Safest,
	/** Travel cost and danger weighed against the amount (see FZoneResourceQuery weights). */
	Balanced
};

/** A search for zones that hold a resource. */
USTRUCT(BlueprintType)
struct ZONERESOURCES_API FZoneResourceQuery
{
	GENERATED_BODY()

	/** Resource looked for. Matches child tags: Resource.Food finds Resource.Food.Fresh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Zones holding less than this are skipped. 0 also returns empty zones that list the resource. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (ClampMin = "0.0"))
	float MinAmount = 1.f;

	/** Only zones under this tag (Zone.Quarter). Empty = everywhere. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (Categories = "Zone"))
	FGameplayTag WithinZone;

	/** Zones under any of these tags are skipped (sealed sections, zones already being searched...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (Categories = "Zone"))
	FGameplayTagContainer ExcludedZones;

	/** Zones must have all these traits (Zone.Trait.*). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources")
	FGameplayTagContainer RequiredTraits;

	/** Zones more dangerous than this are skipped (danger as returned by the subsystem, modifiers included). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxDanger = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources")
	EZoneResourceSort Sort = EZoneResourceSort::Nearest;

	/** Balanced sort: score = TravelCost * TravelWeight + Danger * DangerWeight - Available * AmountWeight (lowest wins). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources")
	float TravelWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources")
	float DangerWeight = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources")
	float AmountWeight = 0.1f;

	/** Skip zones nobody has discovered yet (see UZoneResourceSubsystem::MarkZoneKnown). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources")
	bool bOnlyKnownZones = false;

	/** 0 = all. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone Resources", meta = (ClampMin = "0"))
	int32 MaxResults = 0;
};

/** One zone found by FindZonesWithResource. */
USTRUCT(BlueprintType)
struct ZONERESOURCES_API FZoneResourceQueryResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	FGameplayTag Zone;

	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	TObjectPtr<UZoneDefinition> Definition = nullptr;

	/** Units of the resource currently in the zone (child resource tags summed). */
	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	float Available = 0.f;

	/** Available / max (0..1), 1 when the zone has no cap. */
	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	float Fullness01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	float TravelCost = 0.f;

	/** Danger with live modifiers (power cut, creature sighted...), 0..1. */
	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	float Danger01 = 0.f;

	/** Sort key actually used (lower = better). */
	UPROPERTY(BlueprintReadOnly, Category = "Zone Resources")
	float Score = 0.f;
};

/** A live change of a zone's danger, owned by a source (an incident, a creature sighting...). */
USTRUCT(BlueprintType)
struct ZONERESOURCES_API FZoneDangerModifier
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	FGameplayTag Zone;

	/** Who set it, so it can be removed without touching the others (e.g. "PowerCut", "CreatureSighted"). */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	FName Source;

	/** Added to the zone's danger (can be negative: a cleared zone). */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	float Value = 0.f;

	/** Goes back to 0 day after day (AddDangerModifier: something that happened). False = held by its source. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Zone Resources")
	bool bFades = false;
};

/** Everything the subsystem saves. Self-contained: no pointers. */
USTRUCT(BlueprintType)
struct ZONERESOURCES_API FZoneResourcesSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Zone Resources")
	TArray<FZoneResourceStockState> Stocks;

	/** Live danger modifiers, see UZoneResourceSubsystem::SetDangerModifier. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Zone Resources")
	TArray<FZoneDangerModifier> DangerModifiers;

	/** Zones discovered by the player or the crew (see MarkZoneKnown). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Zone Resources")
	FGameplayTagContainer KnownZones;
};
