#pragma once

#include "CoreMinimal.h"
#include "CreatureBehavior.h"
#include "CreatureBehavior_VentTravel.generated.h"

class APassageHatch;
class USoundBase;

/**
 * The creature takes the ducts: it walks to a vent hatch near it, disappears inside, knocks its
 * way through the ducts toward the player (the sound moves from the entry to the exit), then
 * comes out of a vent near where it believes the player is, ripping the grille out if it is shut.
 * Only hatches with bCreaturesUse and the same VentNetwork are linked.
 *
 * Score: Score x (0.5 + aggression / 2) while the player is known, farther than MinTargetDistance,
 * with an entry within EntryRadius of the creature and an exit within ExitRadius of the player.
 * Add it to an archetype's behaviours (data asset). Locked while inside the ducts.
 */
UCLASS(meta = (DisplayName = "Travel Through Vents"))
class PASSAGESCREATUREBRIDGE_API UCreatureBehavior_VentTravel : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UCreatureBehavior_VentTravel();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	float Score = 60.0f;

	/** Not worth it when the player is closer than this (cm): it just walks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents", meta = (ClampMin = "0.0"))
	float MinTargetDistance = 1500.0f;

	/** Entry vents searched this far from the creature (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents", meta = (ClampMin = "100.0"))
	float EntryRadius = 1500.0f;

	/** Exit vents searched this far from the player's known location (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents", meta = (ClampMin = "100.0"))
	float ExitRadius = 1200.0f;

	/** Never comes out closer than this to the player (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents", meta = (ClampMin = "0.0"))
	float ExitMinDistance = 300.0f;

	/** Speed in the ducts (cm/s, straight line from entry to exit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents", meta = (ClampMin = "50.0"))
	float DuctSpeed = 300.0f;

	/** Time in the ducts is clamped to this range (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	FVector2D TravelTimeRange = FVector2D(3.0f, 20.0f);

	/** Seconds between two knocks in the ducts (random in range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	FVector2D KnockInterval = FVector2D(0.8f, 2.2f);

	/** Knocks, scrapes, claws on sheet metal (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	TArray<TObjectPtr<USoundBase>> KnockSounds;

	/** Played when it comes out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	TObjectPtr<USoundBase> ExitSound;

	/** Waits in the duct (still knocking) while the player looks at the exit, up to MaxExitWait. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	bool bAvoidSeenExit = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents", meta = (ClampMin = "0.0"))
	float MaxExitWait = 8.0f;

	/** Rips out closed grilles (entry and exit). Off: only uses open hatches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vents")
	bool bKickClosedCovers = true;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnTick_Implementation(float DeltaTime) override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	enum class EPhase : uint8 { GoToEntry, InDucts, Done };

	EPhase Phase = EPhase::Done;
	TWeakObjectPtr<APassageHatch> Entry;
	TWeakObjectPtr<APassageHatch> Exit;
	float TravelTime = 0.0f;
	float Elapsed = 0.0f;
	float NextKnock = 0.0f;
	bool bHidden = false;

	bool FindRoute(const FCreatureKnowledge& Knowledge, APassageHatch*& OutEntry, APassageHatch*& OutExit) const;
	bool IsUsable(const APassageHatch* Hatch) const;
	void EnterDucts();
	void LeaveDucts(APassageHatch* Through, bool bFinish = true);
	void SetCreatureHidden(bool bHide);
};
