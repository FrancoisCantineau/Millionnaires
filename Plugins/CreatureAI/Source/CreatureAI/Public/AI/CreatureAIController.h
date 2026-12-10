#pragma once

#include "CoreMinimal.h"
#include "AI/EnemyAIController.h"
#include "CreatureAIController.generated.h"

class UCreatureBrainComponent;
class UCreatureArchetype;
struct FAIStimulus;

/**
 * AI controller of creatures. On possess it reads the pawn's UCreatureComponent, tunes sight and
 * hearing from the archetype and starts the brain. Without a creature component (or archetype) it
 * behaves exactly like AEnemyAIController (behavior tree).
 */
UCLASS()
class CREATUREAI_API ACreatureAIController : public AEnemyAIController
{
	GENERATED_BODY()

public:
	ACreatureAIController();

	UFUNCTION(BlueprintPure, Category = "Creature")
	UCreatureBrainComponent* GetBrain() const { return Brain; }

	/** Archetype used when the pawn has no creature component (spawned plain pawns). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature")
	TObjectPtr<UCreatureArchetype> DefaultArchetype;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual UBehaviorTree* ResolveBehaviorTree(APawn* InPawn) const override;

	UFUNCTION()
	void HandleCreaturePerception(AActor* Actor, FAIStimulus Stimulus);

	UCreatureArchetype* FindArchetype(const APawn* InPawn) const;
	void ApplySenses(const UCreatureArchetype& Archetype);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature")
	TObjectPtr<UCreatureBrainComponent> Brain;
};
