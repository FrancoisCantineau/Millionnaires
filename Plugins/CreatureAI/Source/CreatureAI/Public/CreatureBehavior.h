#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CreatureTypes.h"
#include "CreatureBehavior.generated.h"

class AAIController;
class APawn;
class UCreatureBrainComponent;

/**
 * One thing a creature can do (hunt in the dark, freeze in the light, back off when seen...).
 *
 * Every think the brain asks each behaviour for a score (EvaluateScore) and runs the best one
 * (OnEnter, OnTick every frame, OnThink every think, OnExit). Scores are open-ended; conventions:
 *   1000  hard reactions that must win at once (frozen by light)
 *    300  attack
 *    200  react to being seen
 *    100  hunt / chase
 *     50  investigate, lure, stalk
 *      1  idle / wander
 * A behaviour ends by calling Finish() (optional cooldown) or simply by losing the score race.
 * Passive behaviours (bPassive) are never "running": they get OnThink every think next to the
 * running one (e.g. making lights sputter around the player).
 *
 * Subclass in C++ or in Blueprint. Keep per-creature state in member variables: each creature
 * owns its own copy of the archetype's behaviours.
 */
UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced, CollapseCategories)
class CREATUREAI_API UCreatureBehavior : public UObject
{
	GENERATED_BODY()

	friend class UCreatureBrainComponent;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bEnabled = true;

	/** Never selected; gets OnThink every think alongside the running behaviour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bPassive = false;

	/** Final score multiplier (tune an archetype without touching the behaviour). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0.0"))
	float ScoreMultiplier = 1.0f;

	/** Random mood: the score is multiplied by a value in [1 - MoodJitter, 1 + MoodJitter], re-rolled
	 *  every archetype MoodPeriod. Makes two creatures of the same kind act differently. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MoodJitter = 0.0f;

	/** Seconds before an equal-or-weaker behaviour may take over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0.0"))
	float MinActiveTime = 0.3f;

	/** Seconds this behaviour scores 0 after it called Finish(). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0.0"))
	float CooldownAfterFinish = 0.0f;

	/** Only a candidate while the brain holds all these state tags (Creature.State.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (Categories = "Creature.State"))
	FGameplayTagContainer RequiredStateTags;

	/** Never a candidate while the brain holds any of these state tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (Categories = "Creature.State"))
	FGameplayTagContainer BlockedByStateTags;

	/** While locked (e.g. attack wind-up) only a score of at least this value can interrupt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	float LockedInterruptScore = 1000.0f;

	// --- Overridables ---

	/** How much the creature wants to do this now. 0 or less = not a candidate. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Creature Behavior")
	float EvaluateScore(const FCreatureKnowledge& Knowledge);

	UFUNCTION(BlueprintNativeEvent, Category = "Creature Behavior")
	void OnEnter();

	UFUNCTION(BlueprintNativeEvent, Category = "Creature Behavior")
	void OnExit();

	/** Every frame while running. */
	UFUNCTION(BlueprintNativeEvent, Category = "Creature Behavior")
	void OnTick(float DeltaTime);

	/** Every think while running (or always, for passive behaviours). */
	UFUNCTION(BlueprintNativeEvent, Category = "Creature Behavior")
	void OnThink(const FCreatureKnowledge& Knowledge);

	// --- Helpers ---

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	UCreatureBrainComponent* GetBrain() const { return OwningBrain.Get(); }

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	APawn* GetPawn() const;

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	AAIController* GetController() const;

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	const FCreatureKnowledge& GetKnowledge() const;

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	bool IsActive() const { return bActive; }

	/** Seconds since OnEnter. */
	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	float GetActiveTime() const { return ActiveTime; }

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	bool IsOnCooldown() const;

	/** Ends this behaviour: the brain picks another one at the next think. */
	UFUNCTION(BlueprintCallable, Category = "Creature Behavior")
	void Finish(float CooldownOverride = -1.0f);

	/** While locked, only LockedInterruptScore or more can take over (attack wind-up...). */
	UFUNCTION(BlueprintCallable, Category = "Creature Behavior")
	void SetLocked(bool bInLocked) { bLocked = bInLocked; }

	UFUNCTION(BlueprintPure, Category = "Creature Behavior")
	float GetMood() const { return Mood; }

	/** Name for logs and debug display. */
	virtual FString GetDebugName() const;

	/** Optional extra line for the debug display (phase, target spot...). */
	virtual FString GetDebugState() const { return FString(); }

	virtual UWorld* GetWorld() const override;

	/** Whether Other (scoring OtherScore) may replace this running behaviour now. */
	virtual bool CanBeInterruptedBy(const UCreatureBehavior* Other, float OtherScore) const;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) { return 0.0f; }
	virtual void OnEnter_Implementation() {}
	virtual void OnExit_Implementation() {}
	virtual void OnTick_Implementation(float DeltaTime) {}
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) {}

	/** Time in seconds of the world (0 if none). */
	float Now() const;

private:
	TWeakObjectPtr<UCreatureBrainComponent> OwningBrain;
	bool bActive = false;
	bool bLocked = false;
	bool bFinishRequested = false;
	float ActiveTime = 0.0f;
	float CooldownUntil = -1.0f;
	float Mood = 1.0f;
};
