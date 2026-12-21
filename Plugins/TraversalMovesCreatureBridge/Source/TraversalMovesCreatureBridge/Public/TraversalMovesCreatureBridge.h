#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TraversalMovesCreatureBridge.generated.h"

class UCreatureBrainComponent;
class UTraversalMovesComponent;

/**
 * PROJECT GLUE between TraversalMoves and CreatureAI.
 *  - Every 0.25 s, each creature brain whose target uses Traversal Moves gets
 *    Creature.State.PreyClimbing while that target mantles, vaults, hangs or is on a ladder, and
 *    Creature.State.PreyProne while it lies down. Archetypes decide what that means (require it for
 *    Ambush Climber, block a retreat with it...).
 *  - Adds the Ambush Climber behaviour (this plugin).
 *  - Hearing needs nothing here: Traversal Moves reports its noises to AI hearing itself.
 * Disable this plugin and creatures ignore how the player moves.
 */
UCLASS()
class TRAVERSALMOVESCREATUREBRIDGE_API UTraversalMovesCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Traversal Moves component of Brain's current target (null if none). */
	static UTraversalMovesComponent* GetTargetMoves(const UCreatureBrainComponent* Brain);

	/** Sets the Prey* state tags of Brain. */
	static void SyncBrain(UCreatureBrainComponent* Brain);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void SyncAll();

	FTimerHandle SyncTimer;
};
