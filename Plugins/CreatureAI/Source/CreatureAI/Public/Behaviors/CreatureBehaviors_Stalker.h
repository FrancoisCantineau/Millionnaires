#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehaviors_Stalker.generated.h"

class USoundBase;

/**
 * Caught in the player's eyes: holds the gaze a moment (random, so it is never predictable), then
 * slowly backs away into the dark while still facing the player, until the player can no longer
 * see it. Then it is "hidden" (Creature.State.Hidden) and other behaviours take over.
 * Score: Score while seen (and until it is hidden again).
 *
 * The evolution of EnemyAI's FleeUntilHidden: same idea, with the camera view, light and a stare.
 */
UCLASS(meta = (DisplayName = "Retreat When Seen"))
class CREATUREAI_API UCreatureBehavior_RetreatWhenSeen : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_RetreatWhenSeen();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat")
	float Score = 200.0f;

	/** Seconds it stares back before moving (random in range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat")
	FVector2D StareTimeRange = FVector2D(0.4f, 1.8f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat")
	ECreatureSpeed Speed = ECreatureSpeed::Sneak;

	/** Keep facing the player while backing away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat")
	bool bBackAway = true;

	/** Escape spots are searched this far from the creature (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat", meta = (ClampMin = "100.0"))
	float SearchRadius = 1200.0f;

	/** Seconds out of sight before it counts as hidden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat", meta = (ClampMin = "0.0"))
	float HiddenConfirmTime = 0.4f;

	/** Gives up (and just stares) after this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat", meta = (ClampMin = "1.0"))
	float MaxDuration = 10.0f;

	/** Cornered closer than this with nowhere to go: becomes Emboldened (attacks). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retreat", meta = (ClampMin = "0.0"))
	float CorneredDistance = 250.0f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	bool StartRetreat(const FCreatureKnowledge& Knowledge);

	enum class EPhase : uint8 { Stare, Retreat, Standoff };
	EPhase Phase = EPhase::Stare;
	float StareTime = 1.0f;
	float HiddenTime = 0.0f;
	int32 Attempts = 0;
	FVector EscapeSpot = FVector::ZeroVector;
};

/**
 * The elite's signature move: out of the player's sight, it goes to a dark spot behind the player
 * (near a corner), walking if the way is short, else "through the walls" (shadow step) when nobody
 * looks. It waits there, then reveals itself (a breath, a knock) so that the player turns around
 * and catches it in the corner. After a few sightings (fewer when aggressive) it stops hiding and
 * becomes Emboldened: the hunt and the attack take over. If the player does not turn around, it
 * creeps closer each time.
 * Score: Score while the player is known and does not see the creature.
 */
UCLASS(meta = (DisplayName = "Flank Through Shadows"))
class CREATUREAI_API UCreatureBehavior_Flank : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_Flank();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank")
	float Score = 80.0f;

	/** Distance band of ambush spots around the player (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank")
	FVector2D SpotDistance = FVector2D(350.0f, 1000.0f);

	/** Each unanswered reveal brings the next spot closer (x this, down to SpotDistance.X). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank", meta = (ClampMin = "0.2", ClampMax = "1.0"))
	float CloserFactor = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank")
	ECreatureSpeed Speed = ECreatureSpeed::Walk;

	/** Walks there if the path is at most this long (cm); otherwise shadow steps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank", meta = (ClampMin = "0.0"))
	float MaxWalkPath = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank")
	bool bAllowShadowStep = true;

	/** Seconds waiting in ambush before a reveal (random in range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank")
	FVector2D AmbushTimeRange = FVector2D(3.0f, 9.0f);

	/** Reveals only if the player is within this distance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank", meta = (ClampMin = "0.0"))
	float RevealDistance = 1100.0f;

	/** Seconds it waits after a reveal for the player to turn around. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank", meta = (ClampMin = "0.5"))
	float RevealWaitTime = 6.0f;

	/** Sightings before it stops hiding (at aggression 0; down to 1 at aggression 1). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank", meta = (ClampMin = "0"))
	int32 SightingsBeforeEmboldened = 4;

	/** Optional extra reveal sounds (one picked at random), on top of the archetype's Reveal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flank")
	TArray<TObjectPtr<USoundBase>> RevealSounds;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	enum class EPhase : uint8 { FindSpot, Travel, Ambush, Revealed };

	void FindSpot(const FCreatureKnowledge& Knowledge);
	void EnterAmbush();
	void Reveal(const FCreatureKnowledge& Knowledge);
	bool IsSpotStillGood(const FCreatureKnowledge& Knowledge) const;
	int32 GetEffectiveSightings(float Aggression) const;
	float ThinkStep() const;

	EPhase Phase = EPhase::FindSpot;
	FVector Spot = FVector::ZeroVector;
	float PhaseTime = 0.0f;
	float AmbushTime = 5.0f;
	float CurrentMaxDistance = 1000.0f;
	int32 Failures = 0;
	/** Sightings already "spent" on a previous bold phase. */
	int32 SightingsBaseline = 0;
	bool bHasRevealToken = false;
};

/**
 * Watches the player from a dark spot in front of them, far enough to be a shape in the dark the
 * player may or may not make out. Shine a light on it and it backs away (Retreat When Seen).
 * Score: Score while known and unseen; competes with Flank (give both some MoodJitter).
 */
UCLASS(meta = (DisplayName = "Watch From The Dark"))
class CREATUREAI_API UCreatureBehavior_Watch : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_Watch();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Watch")
	float Score = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Watch")
	FVector2D SpotDistance = FVector2D(800.0f, 1800.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Watch")
	FVector2D WatchTimeRange = FVector2D(4.0f, 10.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Watch")
	ECreatureSpeed Speed = ECreatureSpeed::Sneak;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	FVector Spot = FVector::ZeroVector;
	float WatchTime = 5.0f;
	float Watched = 0.0f;
	bool bArrived = false;
};

/**
 * Plays a lure from where it hides: a crewmate calling for help, knocking, footsteps, a radio.
 * Best on a creature that is never seen (the "Echo"). Score: Score when the player is in the
 * distance band, does not see it, and the cooldown is over.
 */
UCLASS(meta = (DisplayName = "Lure"))
class CREATUREAI_API UCreatureBehavior_Lure : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_Lure();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure")
	float Score = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure")
	TArray<TObjectPtr<USoundBase>> Sounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure")
	FVector2D DistanceRange = FVector2D(700.0f, 2500.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure")
	FVector2D CooldownRange = FVector2D(20.0f, 45.0f);

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
};
