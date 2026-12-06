#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_AbilityChoice.generated.h"

/**
 * Picks the first ability (by priority) that the pawn can activate right now and writes
 * its index into SelectedAbilityIndexKey. The pawn must implement IAbilityListOwner
 * and have an ability system component. Fails if nothing can be activated.
 */
UCLASS(Blueprintable)
class ENEMYAI_API UBTTask_AbilityChoice : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_AbilityChoice();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector SelectedAbilityIndexKey;
};
