#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrowthObstruction.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UGrowthStageComponent;

/**
 * Growth that closes a doorway, a corridor or a duct once its area is overgrown: a membrane, a
 * curtain of roots. Cut it (regrows after a few game hours) or burn it (stays away longer).
 * Give it a mesh in Blueprint, size the Blocker to the opening, set the Growth component's area
 * (or tag the actor with the zone). Both the mesh and the Blocker carry the "Growth" tag.
 */
UCLASS(Blueprintable)
class ORGANICGROWTH_API AGrowthObstruction : public AActor
{
	GENERATED_BODY()

public:
	AGrowthObstruction();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<USceneComponent> Root;

	/** What the player sees. Collides like the Blocker once grown. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UStaticMeshComponent> GrowthMesh;

	/** Blocks pawns, shots and traces (the torch finds it) while grown. Size it to the opening. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Growth")
	TObjectPtr<UGrowthStageComponent> Growth;
};
