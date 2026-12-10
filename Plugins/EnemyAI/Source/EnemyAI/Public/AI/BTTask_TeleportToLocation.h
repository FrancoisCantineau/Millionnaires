// BTTask_TeleportToLocation.h
#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_TeleportToLocation.generated.h"

/**
 * Instant task: teleports the controlled pawn to the location stored in LocationKey (a vector, or
 * an actor's location). Used by enemies that "move through the walls" once nobody sees them.
 *
 * Safety: the point is projected on the navmesh (optional) and the move is refused while the
 * target still sees the pawn's start or end point (optional), so the player never sees the jump.
 */
UCLASS()
class ENEMYAI_API UBTTask_TeleportToLocation : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_TeleportToLocation();

	/** Destination (vector or actor key). */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector LocationKey;

	/** Optional: whoever must not witness the jump (usually TargetActor). */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector WatcherKey;

	/** Fail instead of teleporting while the watcher sees the start or the destination. */
	UPROPERTY(EditAnywhere, Category = "Teleport")
	bool bRequireUnseen = true;

	/** Snap the destination onto the navmesh (fails if there is none nearby). */
	UPROPERTY(EditAnywhere, Category = "Teleport")
	bool bProjectToNavMesh = true;

	/** Keep the pawn's yaw facing the watcher after the jump. */
	UPROPERTY(EditAnywhere, Category = "Teleport")
	bool bFaceWatcher = true;

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

#if WITH_EDITOR
	virtual FString GetStaticDescription() const override;
#endif
};
