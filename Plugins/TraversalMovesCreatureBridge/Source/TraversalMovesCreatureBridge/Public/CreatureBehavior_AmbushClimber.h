#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehavior_AmbushClimber.generated.h"

/**
 * The player climbs a ladder, hangs from a ledge or pulls themself onto a catwalk: hands busy, no
 * weapon. The creature runs to where the climb ends (top or foot of the ladder, edge of the ledge)
 * and waits there, facing the player. When the climb ends, other behaviours take over (Attack
 * scores higher at that distance).
 * Score: Score while the target is known, climbing (Creature.State.PreyClimbing, required by
 * default) and within MaxDistance.
 */
UCLASS(meta = (DisplayName = "Ambush Climber"))
class TRAVERSALMOVESCREATUREBRIDGE_API UCreatureBehavior_AmbushClimber : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_AmbushClimber();

	/** Between hunt (100) and reacting to being seen (200). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambush")
	float Score = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambush", meta = (ClampMin = "0.0"))
	float MaxDistance = 2500.0f;

	/** Waits this far from the end of the climb (cm), on the creature's side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambush", meta = (ClampMin = "0.0"))
	float WaitDistance = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambush")
	ECreatureSpeed Speed = ECreatureSpeed::Run;

	/** Gives up after this many seconds (the player may hang there forever). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambush", meta = (ClampMin = "0.0"))
	float MaxDuration = 15.0f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	/** Where to wait, from the target's move destination. False if the target does not climb any more. */
	bool ComputeWaitSpot(FVector& OutSpot) const;

	FVector CurrentSpot = FVector::ZeroVector;
	bool bHasSpot = false;
	bool bWaiting = false;
};
