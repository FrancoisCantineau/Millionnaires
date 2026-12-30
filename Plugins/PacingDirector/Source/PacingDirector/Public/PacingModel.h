#pragma once

#include "CoreMinimal.h"
#include "PacingTypes.h"

/**
 * The rules of the pacing, without the engine: no world, no event, no random. Tools/Pacing compiles this
 * very file and plays hours of it (python3 Tools/Pacing/run_pacing.py), so keep it to basic types.
 *
 * Intensity = the load of what just happened, or what is measured on the player if that is more.
 */
class PACINGDIRECTOR_API FPacingModel
{
public:
	void Configure(const FPacingTuning& InTuning, const TArray<FPacingKindRule>& InRules);

	/** Back to the calm of a level that starts. */
	void Reset();

	void Tick(float DeltaSeconds);

	/** Seconds before asking again, 0 = go. A kind without a rule is never held. */
	float GetWait(FName Kind, FName Asker);

	void Report(FName Kind, FName Asker);

	/** The player got something done: a rise ends there, in a short calm. */
	void Relieve();

	/** Straight to a phase (a script, a test, a player who just went down). */
	void SetPhase(EPacingPhase NewPhase);

	/** How hard the moment is, 0..1, from outside (fear). */
	void SetMeasured(float Value) { Measured = FMath::Clamp(Value, 0.f, 1.f); }

	/** How bad a state the player is in, 0..1. The worst source counts. 0 removes it. */
	void SetStrain(FName Source, float Value);

	EPacingPhase GetPhase() const { return Phase; }
	float GetPhaseTime() const { return PhaseTime; }
	float GetIntensity() const { return FMath::Max(Load, Measured); }
	float GetLoad() const { return Load; }
	float GetStrain() const;
	/** What fits now. */
	float GetCeiling() const;
	/** 0..1 through the rise, 1 in a crest, 0 in a calm. */
	float GetRise01() const;
	float GetCalmLeft() const { return Phase == EPacingPhase::Calm ? FMath::Max(0.f, CalmLength - PhaseTime) : 0.f; }
	const FPacingKindRule* FindRule(FName Kind) const;

	/** Over 0 once each time the silence has lasted too long: 1, then 2 if still nothing, up to 3. */
	int32 TakeNudge();

private:
	struct FPending
	{
		FName Kind;
		FName Asker;
		double Since = 0.0;
		/** Not back by then: it gave up. */
		double Expires = 0.0;
	};

	FPacingTuning Tuning;
	TArray<FPacingKindRule> Rules;

	EPacingPhase Phase = EPacingPhase::Calm;
	double Now = 0.0;
	float PhaseTime = 0.f;
	float CalmLength = 0.f;
	float Load = 0.f;
	float Measured = 0.f;
	float Silence = 0.f;
	int32 NudgeLevel = 0;
	int32 NudgeReady = 0;
	double LastOverdue = -1000.0;

	TMap<FName, float> Strains;
	TMap<FName, double> LastByKind;
	TArray<FPending> Pending;

	/** 0 if the moment is right, else how long it may last. */
	float GetHold(const FPacingKindRule& Rule) const;
	void Enter(EPacingPhase NewPhase, float InCalmLength);
	int32 FindPending(FName Kind, FName Asker) const;
};
