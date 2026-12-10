#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehaviors_Light.generated.h"

/**
 * The creature cannot move in the light. As soon as enough light reaches it (a lamp, the player's
 * flashlight, an emergency light) it freezes in its pose, mid-step; it moves again the instant the
 * light goes away: a power cut, a flickering lamp, a dying battery, the player looking elsewhere.
 * Score: Score (wins over everything, even an attack wind-up).
 *
 * Variant "statue": bAlsoFreezeWhenSeen freezes it whenever the player sees it, lit or not.
 */
UCLASS(meta = (DisplayName = "Freeze In Light"))
class CREATUREAI_API UCreatureBehavior_FreezeInLight : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_FreezeInLight();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Freeze")
	float Score = 1000.0f;

	/** Lux on the creature that freezes it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Freeze", meta = (ClampMin = "0.0"))
	float FreezeIlluminance = 0.25f;

	/** Lux under which it moves again (keep it a bit lower than FreezeIlluminance). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Freeze", meta = (ClampMin = "0.0"))
	float UnfreezeIlluminance = 0.15f;

	/** Also frozen while the player sees it, even in the dark. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Freeze")
	bool bAlsoFreezeWhenSeen = false;

	/** Publish Event.Threat.Frozen / Moved and play the archetype's freeze / unfreeze sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Freeze")
	bool bAnnounce = true;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual FString GetDebugState() const override;
};

/**
 * Passive: while the creature is close to the player, the lights around the player sputter now
 * and then and the flashlight stutters (Event.Threat.Disturb, handled by bridges and the
 * flashlight). The darkness it makes also lets light-bound creatures move.
 */
UCLASS(meta = (DisplayName = "Disturb Lights (passive)"))
class CREATUREAI_API UCreatureBehavior_DisturbLights : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_DisturbLights();

	/** Creature-to-player distance under which it disturbs (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Disturb", meta = (ClampMin = "0.0"))
	float Radius = 1000.0f;

	/** Seconds between two disturbances (random in range), shortened by aggression. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Disturb")
	FVector2D IntervalRange = FVector2D(8.0f, 18.0f);

	/** Only while the player does not see the creature. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Disturb")
	bool bOnlyWhenUnseen = true;

protected:
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;

private:
	float NextTime = -1.0f;
};
