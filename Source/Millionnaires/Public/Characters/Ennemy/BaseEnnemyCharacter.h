#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "AI/AIBehaviorTreeSource.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BaseEnnemyCharacter.generated.h"

class UBehaviorTree;

/**
 * Base of the game's enemies: a BaseCharacter (GAS, stats, death) that tells the
 * AEnemyAIController which behavior tree to run.
 */
UCLASS()
class MILLIONNAIRES_API ABaseEnnemyCharacter : public ABaseCharacter, public IAIBehaviorTreeSource
{
	GENERATED_BODY()

protected:
	ABaseEnnemyCharacter(const FObjectInitializer& ObjectInitializer);

public:
	/** Behavior tree run by the AI controller (unless the controller sets its own). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	//~ IAIBehaviorTreeSource
	virtual UBehaviorTree* GetBehaviorTree_Implementation() const override { return BehaviorTree; }
};
