#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BehaviorTree/BTTaskNode.h"
#include "CreatureSpotFinder.h"
#include "CreatureTypes.h"
#include "CreatureBTNodes.generated.h"

/**
 * Behavior tree building blocks for creatures driven by a tree instead of the brain (e.g.
 * BT_MainEnemy): light on the pawn, "does the player see me", dark hidden spots.
 */

/** Passes while the light on the controlled pawn is at least MinIlluminance (lux). Use "Inverse
 *  Condition" for "in the dark". Re-evaluates every Interval and aborts per Observer Aborts. */
UCLASS(meta = (DisplayName = "Is Lit (Light Sense)"))
class CREATUREAI_API UBTDecorator_IsLit : public UBTDecorator
{
	GENERATED_BODY()

public:
	UBTDecorator_IsLit();

	UPROPERTY(EditAnywhere, Category = "Light", meta = (ClampMin = "0.0"))
	float MinIlluminance = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Light", meta = (ClampMin = "0.05"))
	float Interval = 0.1f;

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;
#if WITH_EDITOR
	virtual FString GetStaticDescription() const override;
#endif

private:
	struct FMemory
	{
		float Timer = 0.0f;
		bool bLastValue = false;
	};
};

/** Passes while the player (TargetActor key) sees the controlled pawn: camera view, walls and
 *  light on the pawn. Re-evaluates every Interval. */
UCLASS(meta = (DisplayName = "Is Seen By Player"))
class CREATUREAI_API UBTDecorator_IsSeenByPlayer : public UBTDecorator
{
	GENERATED_BODY()

public:
	UBTDecorator_IsSeenByPlayer();

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetActorKey;

	UPROPERTY(EditAnywhere, Category = "Perception")
	FCreatureSenses Senses;

	UPROPERTY(EditAnywhere, Category = "Perception", meta = (ClampMin = "0.05"))
	float Interval = 0.15f;

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override;
#if WITH_EDITOR
	virtual FString GetStaticDescription() const override;
#endif

private:
	struct FMemory
	{
		float Timer = 0.0f;
		bool bLastValue = false;
	};
};

/** Finds a spot around the player (TargetActor) with the creature spot finder and writes it to
 *  ResultKey. Query.Center, Viewer and Querier are filled from the keys and the pawn. */
UCLASS(meta = (DisplayName = "Find Shadow Spot"))
class CREATUREAI_API UBTTask_FindShadowSpot : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_FindShadowSpot();

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetActorKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector ResultKey;

	/** Search around the pawn instead of the target (escape spots). */
	UPROPERTY(EditAnywhere, Category = "Spot")
	bool bAroundSelf = false;

	UPROPERTY(EditAnywhere, Category = "Spot")
	FCreatureSpotQuery Query;

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
#if WITH_EDITOR
	virtual FString GetStaticDescription() const override;
#endif
};
