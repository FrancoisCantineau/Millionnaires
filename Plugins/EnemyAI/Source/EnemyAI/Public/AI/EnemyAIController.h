#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;
class UBehaviorTree;
struct FAIStimulus;

/**
 * The one AI controller for enemies.
 *  - Runs a behavior tree: the one set here, or else the one the pawn provides
 *    through IAIBehaviorTreeSource.
 *  - Perceives with sight and hearing and writes what it knows to the blackboard
 *    (target, last known location, visible, confidence). Key names are editable.
 *  - Only hunts pawns controlled by a player, unless bOnlyPerceivePlayers is off. Noises are heard
 *    whoever made them, except other enemies.
 */
UCLASS()
class ENEMYAI_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	/** True if this actor is something the enemy should hunt. */
	bool IsValidTarget(const AActor* Actor) const;

	/** True if a noise made by this actor is worth a look: anything but itself and its own kind. A slammed
	 *  door or a thrown can counts, whoever is behind it. */
	bool IsValidNoiseSource(const AActor* Actor) const;

	/** Behavior tree to run for InPawn (this controller's, else the pawn's). Subclasses driven by
	 *  something else (e.g. a creature brain) return null to run none. */
	virtual UBehaviorTree* ResolveBehaviorTree(APawn* InPawn) const;

public:
	/** Behavior tree to run. Leave empty to use the one provided by the pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** If true, only player-controlled pawns are perceived as targets. */
	UPROPERTY(EditAnywhere, Category = "AI")
	bool bOnlyPerceivePlayers = true;

	/** Confidence assigned the instant sight is lost — perception was perfect right up to that moment. */
	UPROPERTY(EditAnywhere, Category = "AI|Confidence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ConfidenceOnSightLoss = 1.0f;

	/** Confidence assigned when only a noise was heard — deliberately much lower than sight; a
	 *  noise means "something happened over there", never "the player is definitely there". */
	UPROPERTY(EditAnywhere, Category = "AI|Confidence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ConfidenceOnNoise = 0.3f;

	/** Blackboard key names — exposed so you can rename them to match your Blackboard asset without recompiling. */
	UPROPERTY(EditAnywhere, Category = "AI|Blackboard Keys")
	FName TargetActorKeyName = TEXT("TargetActor");

	UPROPERTY(EditAnywhere, Category = "AI|Blackboard Keys")
	FName LastKnownLocationKeyName = TEXT("LastKnownLocation");

	UPROPERTY(EditAnywhere, Category = "AI|Blackboard Keys")
	FName TargetVisibleKeyName = TEXT("TargetVisible");

	UPROPERTY(EditAnywhere, Category = "AI|Blackboard Keys")
	FName ConfidenceKeyName = TEXT("Confidence");

protected:
	UPROPERTY(VisibleAnywhere, Category = "AI")
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComp;

	UPROPERTY(VisibleAnywhere, Category = "AI")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY(VisibleAnywhere, Category = "AI")
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;
};
