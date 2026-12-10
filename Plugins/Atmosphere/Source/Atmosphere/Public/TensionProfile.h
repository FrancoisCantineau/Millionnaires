#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "TensionProfile.generated.h"

/** "When this event arrives on the bus, add this much tension." */
USTRUCT(BlueprintType)
struct ATMOSPHERE_API FTensionEventRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tension")
	FGameplayTag EventTag;

	/** Also react to child tags (Event.Threat catches Event.Threat.Noticed...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tension")
	bool bIncludeChildTags = false;

	/** Added at once, then held and decayed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tension", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float Impulse = 0.2f;

	/** Only if the event happened closer than this to the listener (uses the event Location).
	 *  0 = anywhere on the ship. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tension", meta = (ClampMin = "0.0"))
	float MaxDistance = 0.f;

	/** Only if the event carries one of these tags in AdditionalTags (empty = any). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tension")
	FGameplayTagContainer RequiredAdditionalTags;
};

/**
 * How fear builds and fades. One asset for the game (Project Settings > Game > Atmosphere),
 * swappable at runtime with UTensionSubsystem::SetProfile (a boss level, a calm hub...).
 *
 * Tension (0..1) = impulses (events, scares, held then decaying)
 *                + sustained sources (darkness, power cut around the listener, scripts)
 *                + threat presence (creatures tagged ThreatActorTag, closer and visible = more).
 *
 * Pacing, in the spirit of a horror "director": tension builds up; when it reaches PeakThreshold
 * the scene is at its Peak; once it drops, a Relax phase is forced (no ambient scares, creatures
 * are told to back off through Event.Atmosphere.Lull) so the next scare lands again. Constant
 * fear numbs; contrast is what scares.
 */
UCLASS(BlueprintType)
class ATMOSPHERE_API UTensionProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UTensionProfile();

	// --- Impulses ----------------------------------------------------------------------------

	/** Events that add tension. Empty = the built-in defaults (threats, incidents, loot noise). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulses")
	TArray<FTensionEventRule> EventRules;

	/** Seconds an impulse stays at full value before decaying. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulses", meta = (ClampMin = "0.0"))
	float ImpulseHoldSeconds = 3.f;

	/** Tension lost per second once held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulses", meta = (ClampMin = "0.0"))
	float DecayPerSecond = 0.06f;

	/** Impulses never stack above this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulses", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxImpulse = 0.9f;

	// --- Threats -----------------------------------------------------------------------------

	/** Actor tag carried by creature pawns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Threats")
	FName ThreatActorTag = TEXT("Atmosphere.Threat");

	/** At this distance or closer, a threat gives MaxThreatTension. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Threats", meta = (ClampMin = "0.0"))
	float ThreatNearDistance = 600.f;

	/** Beyond this distance a threat gives nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Threats", meta = (ClampMin = "0.0"))
	float ThreatFarDistance = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Threats", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxThreatTension = 0.5f;

	/** Extra when the listener has a line of sight on the threat. Unseen threats still count:
	 *  hearing something close you cannot see is the scariest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Threats", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VisibleThreatBonus = 0.15f;

	// --- Sustained ---------------------------------------------------------------------------

	/** Tension while the listener stands in the dark (fed by a bridge: lamps, light sensing). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sustained", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DarknessTension = 0.15f;

	/** Tension while the listener's ambience zone has no power. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sustained", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UnpoweredZoneTension = 0.1f;

	// --- Bands -------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bands", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UneasyThreshold = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bands", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TenseThreshold = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bands", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanicThreshold = 0.7f;

	/** A band is left only this much below its threshold (no flickering between two bands). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bands", meta = (ClampMin = "0.0", ClampMax = "0.3"))
	float Hysteresis = 0.05f;

	/** How fast the smoothed tension (sound, screen) follows the real one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bands", meta = (ClampMin = "0.1"))
	float SmoothingSpeed = 1.5f;

	// --- Pacing ------------------------------------------------------------------------------

	/** Tension that makes the scene peak. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PeakThreshold = 0.7f;

	/** The peak lasts at least this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0"))
	float PeakMinSeconds = 4.f;

	/** The peak ends when tension falls this far below PeakThreshold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PeakExitMargin = 0.2f;

	/** Forced calm after a peak (random between X and Y seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	FVector2D RelaxSeconds = FVector2D(30.f, 60.f);

	/** Fills EventRules with the defaults (threats, incidents, loot noise, mission escalation). */
	UFUNCTION(CallInEditor, Category = "Impulses")
	void FillDefaultEventRules();

	/** Built-in rules, used when EventRules is empty. Tags are looked up by name, so a missing
	 *  plugin just means a rule never fires. */
	static TArray<FTensionEventRule> MakeDefaultEventRules();
};
