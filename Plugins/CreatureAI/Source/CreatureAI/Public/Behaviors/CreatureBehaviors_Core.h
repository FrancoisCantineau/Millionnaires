#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehaviors_Core.generated.h"

/**
 * Roams when nothing else matters: random reachable points (inside the territory if any),
 * preferring dark ones, with pauses. Score: Score (tiny).
 */
UCLASS(meta = (DisplayName = "Wander"))
class CREATUREAI_API UCreatureBehavior_Wander : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wander")
	float Score = 1.0f;

	/** Search radius around the territory centre (or the creature). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wander", meta = (ClampMin = "100.0"))
	float Radius = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wander")
	FVector2D PauseRange = FVector2D(2.0f, 6.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wander")
	ECreatureSpeed Speed = ECreatureSpeed::Walk;

	/** Tries a few points and keeps the darkest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wander")
	bool bPreferDark = true;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	bool PickNextPoint();
	FVector Goal = FVector::ZeroVector;
	float PauseUntil = 0.0f;
	bool bMoving = false;
};

/**
 * Goes for the player: repaths toward where the creature believes the player is.
 * Score: Score x (0.5 + aggression / 2) while the player is known and farther than the attack range.
 * Use RequiredStateTags (e.g. Creature.State.Emboldened) for creatures that only hunt once bold.
 */
UCLASS(meta = (DisplayName = "Hunt"))
class CREATUREAI_API UCreatureBehavior_Hunt : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hunt")
	float Score = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hunt")
	ECreatureSpeed Speed = ECreatureSpeed::Run;

	/** Above this aggression it sprints instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hunt", meta = (ClampMin = "0.0", ClampMax = "1.1"))
	float SprintAggression = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hunt", meta = (ClampMin = "0.05"))
	float RepathInterval = 0.35f;

	/** Stops this close to the player (the attack takes over). 0 = 90% of the attack range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hunt", meta = (ClampMin = "0.0"))
	float StopDistance = 0.0f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;

private:
	float GetStopDistance() const;
	float RepathTimer = 0.0f;
};

/**
 * Strikes the player in range: faces, plays the montage, waits the wind-up, then hits (damage or
 * GAS event, see the archetype's attack) if the player is still close, recovers and cools down.
 * Needs the director's attack token. Score: Score.
 */
UCLASS(meta = (DisplayName = "Attack"))
class CREATUREAI_API UCreatureBehavior_Attack : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_Attack();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float Score = 300.0f;

	/** Hit lands only if the player is still within Range x this at the end of the wind-up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "1.0"))
	float HitRangeTolerance = 1.4f;

	/** State tags removed after a hit (e.g. Emboldened: the stalker goes back to the shadows). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (Categories = "Creature.State"))
	FGameplayTagContainer StatesClearedAfterHit;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnTick_Implementation(float DeltaTime) override;
	virtual FString GetDebugState() const override;

private:
	void Hit();

	enum class EPhase : uint8 { Windup, Recovery };
	EPhase Phase = EPhase::Windup;
	float PhaseTime = 0.0f;
	bool bHasToken = false;
};

/**
 * Goes to the last noise heard, faster when loud, then looks around. Blind creatures live on it.
 * Score: Score x loudness (x0.5..x1.5) for a noise heard less than Memory seconds ago.
 */
UCLASS(meta = (DisplayName = "Investigate Noise"))
class CREATUREAI_API UCreatureBehavior_InvestigateNoise : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_InvestigateNoise();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigate")
	float Score = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigate", meta = (ClampMin = "0.0"))
	float Memory = 8.0f;

	/** At or above this loudness it runs there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigate", meta = (ClampMin = "0.0"))
	float RunLoudness = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigate", meta = (ClampMin = "0"))
	int32 LookArounds = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigate", meta = (ClampMin = "0.1"))
	float LookDuration = 1.2f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	float GetNoiseWorldTime(const FCreatureKnowledge& Knowledge) const;
	void GoToNoise(const FCreatureKnowledge& Knowledge);

	float HandledNoiseTime = -1000.0f;
	FVector NoiseGoal = FVector::ZeroVector;
	int32 LooksDone = 0;
	float LookTimer = 0.0f;
	bool bArrived = false;
};
