#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AIBehaviorTreeSource.generated.h"

class UBehaviorTree;

UINTERFACE(MinimalAPI, Blueprintable)
class UAIBehaviorTreeSource : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by pawns that choose their own behavior tree
 * (used by AEnemyAIController when its own BehaviorTreeAsset is empty).
 */
class ENEMYAI_API IAIBehaviorTreeSource
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "AI")
	UBehaviorTree* GetBehaviorTree() const;
};
