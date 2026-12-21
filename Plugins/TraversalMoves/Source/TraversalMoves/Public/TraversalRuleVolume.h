#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "GameplayTagContainer.h"
#include "TraversalRuleVolume.generated.h"

/**
 * Forbids some Traversal Moves inside its brush: no climbing onto the walls of the reactor room,
 * no sliding on the slippery bridge, no prone in the shallow water... A level design tool to stop
 * sequence breaks without invisible walls. Several volumes add up.
 *
 * Single meshes can also refuse to be climbed or hung from: give the actor (or the mesh component)
 * the tag NoMantle or NoLedgeHang.
 */
UCLASS(meta = (DisplayName = "Traversal Rule Volume"))
class TRAVERSALMOVES_API ATraversalRuleVolume : public AVolume
{
	GENERATED_BODY()

public:
	ATraversalRuleVolume();

	/** Moves forbidden inside (Traversal.Move.*; Traversal.Move = all of them). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal", meta = (Categories = "Traversal.Move"))
	FGameplayTagContainer BlockedMoves;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bEnabled = true;

	/** True if Move is blocked by this volume at Location. */
	bool BlocksMoveAt(const FGameplayTag& Move, const FVector& Location) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
