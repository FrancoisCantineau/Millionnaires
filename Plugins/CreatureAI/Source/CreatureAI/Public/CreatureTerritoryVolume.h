#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "GameplayTagContainer.h"
#include "CreatureTerritoryVolume.generated.h"

/**
 * A creature's territory (its lair, its corridors). Place it in the level and point the
 * creature's UCreatureComponent::Territory at it. A territorial creature wanders, hides and
 * ambushes inside it and lets the player go once the player leaves it (plus the archetype leash).
 *
 * ZoneTag links it to the ship's zones (power cuts there wake its creatures, see bridges).
 * Containment uses the volume's bounding box: keep territories as boxes aligned with the level.
 */
UCLASS(meta = (DisplayName = "Creature Territory Volume"))
class CREATUREAI_API ACreatureTerritoryVolume : public AVolume
{
	GENERATED_BODY()

public:
	ACreatureTerritoryVolume(const FObjectInitializer& ObjectInitializer);

	/** Zone of the ship this territory belongs to (Zone.*), hierarchical. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Territory")
	FGameplayTag ZoneTag;

	/** True if Point is inside the territory, grown by Margin (cm). */
	UFUNCTION(BlueprintPure, Category = "Territory")
	bool ContainsPoint(FVector Point, float Margin = 0.0f) const;

	/** Random point inside (not projected on the navmesh). */
	UFUNCTION(BlueprintCallable, Category = "Territory")
	FVector GetRandomPointInside() const;

	UFUNCTION(BlueprintPure, Category = "Territory")
	FBox GetTerritoryBox() const;
};
