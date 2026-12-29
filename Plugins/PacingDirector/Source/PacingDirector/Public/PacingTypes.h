#pragma once

#include "CoreMinimal.h"
#include "PacingTypes.generated.h"

UENUM(BlueprintType)
enum class EPacingPhase : uint8
{
	/** A rest: nothing heavy starts by itself. */
	Calm,
	/** Things may happen, more and more of them. */
	Rising,
	/** The moment itself. Nothing unrelated piles up on it. */
	Crest
};

/** How one kind of beat is paced. */
USTRUCT(BlueprintType)
struct PACINGDIRECTOR_API FPacingKindRule
{
	GENERATED_BODY()

	/** As the system asks for it (Problem, Reveal, Call...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	FName Kind;

	/** How much one of them weighs on the player, 0..1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Load = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	bool bInCalm = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	bool bInCrest = false;

	/** Seconds between two of this kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0", Units = "s"))
	float MinGapSeconds = 0.f;

	/** Held back this long, then it goes whatever the moment, but for the first seconds of a calm. 0 = it can wait for ever. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 0.f;
};

/** The shape of the curve. Real seconds. */
USTRUCT(BlueprintType)
struct PACINGDIRECTOR_API FPacingTuning
{
	GENERATED_BODY()

	/** Calm when a level starts, or a save is loaded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Calm", meta = (ClampMin = "0.0", Units = "s"))
	float StartCalmSeconds = 60.f;

	/** Calm after an ordinary moment (X) and after a long or painful one (Y). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Calm")
	FVector2D CalmSeconds = FVector2D(45.0, 120.0);

	/** A crest this long earns the longest calm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Calm", meta = (ClampMin = "1.0", Units = "s"))
	float LongCrestSeconds = 60.f;

	/** What fits in the rise at its start: the intensity plus the load of what asks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rise", meta = (ClampMin = "0.0"))
	float CeilingStart = 0.4f;

	/** The same after RiseSeconds. Over 1: even the heaviest fits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rise", meta = (ClampMin = "0.0"))
	float CeilingEnd = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rise", meta = (ClampMin = "1.0", Units = "s"))
	float RiseSeconds = 180.f;

	/** A rise that leads nowhere falls back by itself: a false alarm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rise", meta = (ClampMin = "1.0", Units = "s"))
	float MaxRiseSeconds = 480.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crest", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrestIntensity = 0.7f;

	/** The crest is over under this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crest", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrestExitIntensity = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crest", meta = (ClampMin = "0.0", Units = "s"))
	float CrestMinSeconds = 6.f;

	/** The load of what happened halves in this time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Load", meta = (ClampMin = "1.0", Units = "s"))
	float LoadHalfLifeSeconds = 30.f;

	/** Two of the same kind closer than this count as one (a problem and the event that tells it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Load", meta = (ClampMin = "0.0", Units = "s"))
	float MergeSeconds = 2.f;

	/** In a rise, seconds without anything heavy before the director asks for something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence", meta = (ClampMin = "5.0", Units = "s"))
	float NudgeAfterSeconds = 100.f;

	/** From this load on, something did happen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silence", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HeavyLoad = 0.25f;

	/** Taken off the ceiling when the player is in the worst state (strain 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StrainCeilingDrop = 0.35f;
};
