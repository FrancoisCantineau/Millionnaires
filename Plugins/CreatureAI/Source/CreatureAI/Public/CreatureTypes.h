#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "FunctionLibrary/VisibilityLibrary.h"
#include "CreatureTypes.generated.h"

class APawn;
class USoundBase;
class UAnimMontage;

/** How fast the creature moves in each mode (cm/s). */
UENUM(BlueprintType)
enum class ECreatureSpeed : uint8
{
	Sneak,
	Walk,
	Run,
	Sprint
};

USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureSpeeds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speeds", meta = (ClampMin = "0.0"))
	float Sneak = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speeds", meta = (ClampMin = "0.0"))
	float Walk = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speeds", meta = (ClampMin = "0.0"))
	float Run = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Speeds", meta = (ClampMin = "0.0"))
	float Sprint = 650.0f;

	float Get(ECreatureSpeed Mode) const
	{
		switch (Mode)
		{
		case ECreatureSpeed::Sneak: return Sneak;
		case ECreatureSpeed::Walk: return Walk;
		case ECreatureSpeed::Run: return Run;
		default: return Sprint;
		}
	}
};

/** How the creature knows where the player is. */
UENUM(BlueprintType)
enum class ECreatureTracking : uint8
{
	/** Only what it perceives (sight, hearing), with a memory. */
	Perception,
	/** Always knows, within OmniscientRadius; perception beyond. Feels the player nearby. */
	Sense,
	/** Always knows, everywhere (scripted hunts, signature creature). */
	Omniscient
};

USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureSenses
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses")
	ECreatureTracking Tracking = ECreatureTracking::Sense;

	/** Sense / Omniscient: the creature feels the player within this distance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0"))
	float OmniscientRadius = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses")
	bool bUseSight = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0", EditCondition = "bUseSight"))
	float SightRadius = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0", ClampMax = "180.0", EditCondition = "bUseSight"))
	float PeripheralVisionAngle = 70.0f;

	/** The creature only sees the player if the player is lit (lamp, own flashlight) or within DarkSightRange. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (EditCondition = "bUseSight"))
	bool bSightNeedsLight = true;

	/** Distance under which the creature sees the player even in the dark (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0", EditCondition = "bUseSight"))
	float DarkSightRange = 600.0f;

	/** A player carrying a lit light (flashlight) is visible from afar, even in the dark. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (EditCondition = "bUseSight"))
	bool bSeesCarriedLights = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses")
	bool bUseHearing = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0", EditCondition = "bUseHearing"))
	float HearingRange = 2000.0f;

	/** A noise from a place it searched for nothing seems this much quieter (1 = it falls for it every time). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "bUseHearing"))
	float FooledNoiseScale = 0.4f;

	/** Seconds it stays wary of such a place. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0", EditCondition = "bUseHearing"))
	float FooledSeconds = 45.0f;

	/** Seconds the creature remembers where it last perceived the player (Perception tracking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Senses", meta = (ClampMin = "0.0"))
	float MemoryDuration = 12.0f;

	/** How the player sees this creature: lux on the creature above which it is noticeable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Being Seen", meta = (ClampMin = "0.0"))
	float NoticeIlluminance = 0.25f;

	/** Within this distance the player notices the creature even in the dark (silhouette, breath). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Being Seen", meta = (ClampMin = "0.0"))
	float NoticeDistanceInDark = 300.0f;

	/** Beyond this distance the player never notices the creature. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Being Seen", meta = (ClampMin = "0.0"))
	float MaxNoticeDistance = 3500.0f;

	/** Share of the creature's body that must be visible (0.2 = one of five sample points). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Being Seen", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinVisibleFraction = 0.2f;
};

USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureSounds
{
	GENERATED_BODY()

	/** When the creature notices the player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> Notice = nullptr;

	/** When it freezes in the light (creak, bone crack). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> Freeze = nullptr;

	/** When it starts moving again in the dark (skitter). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> Unfreeze = nullptr;

	/** When it shows itself behind the player (breath, knock, whisper). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> Reveal = nullptr;

	/** When the player catches it and it starts backing off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> Retreat = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> Attack = nullptr;

	/** After a shadow step (distant thud in the ducts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TObjectPtr<USoundBase> ShadowStep = nullptr;
};

USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureAttack
{
	GENERATED_BODY()

	/** Distance (cm) from which the attack starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0"))
	float Range = 160.0f;

	/** Damage dealt if no ability handles the attack. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0"))
	float Damage = 25.0f;

	/** If set, the attack sends this gameplay event to the creature's ability system (target in the
	 *  payload) instead of dealing Damage directly: a GAS ability does the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	FGameplayTag AbilityEventTag;

	/** Seconds between the start of the attack and the hit (the player can still escape or freeze it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0"))
	float WindupTime = 0.45f;

	/** Seconds after the hit before the creature does anything else. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0"))
	float RecoveryTime = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0"))
	float Cooldown = 2.5f;

	/** Played on the creature (ACharacter) when the attack starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	TObjectPtr<UAnimMontage> Montage = nullptr;
};

/** A noise reaching one creature. Bridges may muffle it (a wall in between). */
struct CREATUREAI_API FCreatureHeardNoise
{
	FVector Location = FVector::ZeroVector;
	float Loudness = 0.0f;
	/** Who made it. May be null. */
	TWeakObjectPtr<AActor> Source;
	FName Tag;
};

/** How well one creature can perceive its target now. Bridges lower it (crouched in the dark, hidden). */
struct CREATUREAI_API FCreatureTargetView
{
	/** Scale of the distance it feels the target from (OmniscientRadius). */
	float FeelScale = 1.0f;
	/** Scale of the distance it sees the target from. */
	float SightScale = 1.0f;
	/** How much the light the target carries shows. */
	float GlowScale = 1.0f;
	/** In a hiding spot: neither seen nor felt. */
	bool bConcealed = false;
};

/** What the creature knows this instant. Updated by the brain every think. */
USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureKnowledge
{
	GENERATED_BODY()

	/** The player (pawn) the creature cares about. */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	TObjectPtr<APawn> Target = nullptr;

	/** The creature knows where the target is right now (felt, seen or just heard). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	bool bTargetKnown = false;

	/** Where the creature believes the target is. */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float DistanceToTarget = 0.0f;

	/** The creature sees the target (sight sense, light rules applied). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	bool bCanSeeTarget = false;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float TimeSinceTargetPerceived = 1000.0f;

	/** The player sees the creature right now (view, line of sight and light). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	bool bSeenByTarget = false;

	/** Seconds of the current sighting (0 when not seen). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float SeenDuration = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float TimeSinceSeenByTarget = 1000.0f;

	/** Number of sightings since spawn. */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	int32 TimesSeenByTarget = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	FActorViewInfo ViewByTarget;

	/** Light on the creature (lux). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float SelfIlluminance = 0.0f;

	/** Light on the target (lux). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float TargetIlluminance = 0.0f;

	/** The target carries a lit light (flashlight on). */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	bool bTargetCarriesLight = false;

	/** How much of that light shows: 1 = full beam, less when it is dimmed or covered. */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float TargetGlow = 1.0f;

	/** The target is out of sight in a hiding spot: neither seen nor felt, whatever the senses. */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	bool bTargetConcealed = false;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	FVector NoiseLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float NoiseLoudness = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float TimeSinceNoise = 1000.0f;

	/** Current aggression from the director (0..1), boosted by the Emboldened state. */
	UPROPERTY(BlueprintReadOnly, Category = "Knowledge")
	float Aggression = 0.0f;
};
