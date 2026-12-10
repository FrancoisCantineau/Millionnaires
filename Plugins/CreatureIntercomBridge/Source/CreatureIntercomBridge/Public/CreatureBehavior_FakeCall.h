#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehavior_FakeCall.generated.h"

class AIntercomStation;

/**
 * The Mimic's trap. When the player is far and does not see it, a creature standing near an
 * intercom box calls the control room with a voice the player already heard (a lost crewmate,
 * a teammate), then hides near that box: while the call rings, and for AmbushSeconds after the
 * player picked it up (they may come). Missed or hung up without an answer: it gives up.
 *
 * Never systematic: the intercom rations impostors (Project Settings > Intercom). How to catch
 * it: it answers questions with lines it heard (off-topic, a place that is not the box shown on
 * the console), and its voice has no breath nor room tone under it.
 * Add it to the Mimic archetype (creature_setup.py does it when this plugin is enabled).
 */
UCLASS(meta = (DisplayName = "Fake Intercom Call"))
class CREATUREINTERCOMBRIDGE_API UCreatureBehavior_FakeCall : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_FakeCall();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fake Call")
	float Score = 45.0f;

	/** The player must be at least this far (a call from next door is pointless). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fake Call", meta = (ClampMin = "0.0"))
	float MinPlayerDistance = 1800.0f;

	/** The box it calls from must be this close to the creature. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fake Call", meta = (ClampMin = "100.0"))
	float MaxStationDistance = 1200.0f;

	/** It waits this far from the box (out of the doorway). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fake Call", meta = (ClampMin = "0.0"))
	float AmbushOffset = 250.0f;

	/** Seconds it lies in wait after the call was answered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fake Call", meta = (ClampMin = "0.0"))
	float AmbushSeconds = 120.0f;

	/** Seconds before it tries again (random in [X, Y]); the intercom's own spacing applies too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fake Call")
	FVector2D CooldownRange = FVector2D(90.0f, 180.0f);

	virtual FString GetDebugState() const override;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnExit_Implementation() override;

private:
	AIntercomStation* FindCallingStation() const;
	void GiveUp();

	TWeakObjectPtr<AIntercomStation> Station;
	FVector AmbushSpot = FVector::ZeroVector;
	int32 CallId = 0;
	float AmbushUntil = -1.0f;
};
