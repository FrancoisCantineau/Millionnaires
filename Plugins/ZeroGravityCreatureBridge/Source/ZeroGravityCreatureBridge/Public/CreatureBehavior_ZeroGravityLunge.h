#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehavior_ZeroGravityLunge.generated.h"

/**
 * Zero gravity only (requires Creature.State.Weightless): the creature kicks off and flies straight
 * at the player across the room, then the Attack behaviour takes over if it lands close enough.
 * Best on creatures whose Zero Gravity Movement response is Cling: they stay on the walls, then leap.
 * Score: Score while the player is seen between MinDistance and MaxDistance. Needs a Zero Gravity
 * Movement component on the creature pawn.
 */
UCLASS(meta = (DisplayName = "Zero-G Lunge"))
class ZEROGRAVITYCREATUREBRIDGE_API UCreatureBehavior_ZeroGravityLunge : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_ZeroGravityLunge();

	/** Between hunt (100) and attack (300). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge")
	float Score = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0.0"))
	float MinDistance = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0.0"))
	float MaxDistance = 1800.0f;

	/** Launch speed (cm/s). The player floats at about 500: a lunge is faster, but readable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0.0"))
	float LungeSpeed = 950.0f;

	/** Seconds the creature crouches and aims before kicking off (the player's chance to react). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0.0"))
	float WindupTime = 0.6f;

	/** Seconds in flight before it may do something else. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0.0"))
	float FlightTime = 1.0f;

	/** Only when the creature sees the player (else it leaps at where it believes the player is). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge")
	bool bRequireSight = true;

	/** Aim this high above the target's location (its chest rather than its feet). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge")
	float AimHeight = 40.0f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnTick_Implementation(float DeltaTime) override;
	virtual FString GetDebugState() const override;

private:
	void Launch();

	bool bLaunched = false;
};
