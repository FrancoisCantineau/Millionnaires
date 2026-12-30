#include "PacingModel.h"

namespace PacingModelPrivate
{
	/** Asking again when nothing tells how long it will last. */
	constexpr float RetrySeconds = 5.f;
	/** Beats held to their limit do not all go in the same second. */
	constexpr double OverdueGapSeconds = 15.0;
	/** Late by this much on the time it was told: it no longer wants to. */
	constexpr double PatienceSeconds = 20.0;
	constexpr int32 MaxNudgeLevel = 3;
}

void FPacingModel::Configure(const FPacingTuning& InTuning, const TArray<FPacingKindRule>& InRules)
{
	Tuning = InTuning;
	Rules = InRules;
}

void FPacingModel::Reset()
{
	Load = 0.f;
	Pending.Reset();
	LastByKind.Reset();
	NudgeLevel = 0;
	Enter(EPacingPhase::Calm, Tuning.StartCalmSeconds);
}

void FPacingModel::Enter(EPacingPhase NewPhase, float InCalmLength)
{
	Phase = NewPhase;
	PhaseTime = 0.f;
	CalmLength = InCalmLength;
	Silence = 0.f;
	NudgeReady = 0;
}

void FPacingModel::SetPhase(EPacingPhase NewPhase)
{
	Enter(NewPhase, static_cast<float>(Tuning.CalmSeconds.Y));
	// Or the old load would undo it at once.
	if (NewPhase == EPacingPhase::Calm)
	{
		Load = FMath::Min(Load, Tuning.CrestExitIntensity);
	}
	else if (NewPhase == EPacingPhase::Crest)
	{
		Load = FMath::Max(Load, Tuning.CrestIntensity);
	}
}

void FPacingModel::Tick(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}
	Now += DeltaSeconds;
	PhaseTime += DeltaSeconds;
	Load *= FMath::Pow(0.5f, DeltaSeconds / FMath::Max(1.f, Tuning.LoadHalfLifeSeconds));

	const float Intensity = GetIntensity();
	const float ShortCalm = static_cast<float>(Tuning.CalmSeconds.X);
	const float LongCalm = static_cast<float>(Tuning.CalmSeconds.Y);
	switch (Phase)
	{
	case EPacingPhase::Calm:
		if (Intensity >= Tuning.CrestIntensity)
		{
			Enter(EPacingPhase::Crest, 0.f); // the player went looking for it
		}
		else if (PhaseTime >= CalmLength)
		{
			Enter(EPacingPhase::Rising, 0.f);
		}
		break;
	case EPacingPhase::Rising:
		if (Intensity >= Tuning.CrestIntensity)
		{
			Enter(EPacingPhase::Crest, 0.f);
		}
		else if (PhaseTime >= Tuning.MaxRiseSeconds)
		{
			Enter(EPacingPhase::Calm, ShortCalm);
		}
		else
		{
			Silence += DeltaSeconds;
			if (Silence >= Tuning.NudgeAfterSeconds && Intensity < Tuning.CrestExitIntensity)
			{
				Silence = 0.f;
				NudgeLevel = FMath::Min(NudgeLevel + 1, PacingModelPrivate::MaxNudgeLevel);
				NudgeReady = NudgeLevel;
			}
		}
		break;
	case EPacingPhase::Crest:
		if (PhaseTime >= Tuning.CrestMinSeconds && Intensity < Tuning.CrestExitIntensity)
		{
			const float Hardship = FMath::Clamp(PhaseTime / FMath::Max(1.f, Tuning.LongCrestSeconds), 0.f, 1.f);
			Enter(EPacingPhase::Calm, FMath::Lerp(ShortCalm, LongCalm, FMath::Max(Hardship, GetStrain())));
		}
		break;
	}
}

int32 FPacingModel::TakeNudge()
{
	const int32 Level = NudgeReady;
	NudgeReady = 0;
	return Level;
}

void FPacingModel::SetStrain(FName Source, float Value)
{
	if (Value <= 0.f)
	{
		Strains.Remove(Source);
	}
	else
	{
		Strains.Add(Source, FMath::Min(Value, 1.f));
	}
}

float FPacingModel::GetStrain() const
{
	float Worst = 0.f;
	for (const TPair<FName, float>& Strain : Strains)
	{
		Worst = FMath::Max(Worst, Strain.Value);
	}
	return Worst;
}

float FPacingModel::GetRise01() const
{
	switch (Phase)
	{
	case EPacingPhase::Rising:
		return FMath::Clamp(PhaseTime / FMath::Max(1.f, Tuning.RiseSeconds), 0.f, 1.f);
	case EPacingPhase::Crest:
		return 1.f;
	default:
		return 0.f;
	}
}

float FPacingModel::GetCeiling() const
{
	return FMath::Lerp(Tuning.CeilingStart, Tuning.CeilingEnd, GetRise01()) - Tuning.StrainCeilingDrop * GetStrain();
}

const FPacingKindRule* FPacingModel::FindRule(FName Kind) const
{
	for (const FPacingKindRule& Rule : Rules)
	{
		if (Rule.Kind == Kind)
		{
			return &Rule;
		}
	}
	return nullptr;
}

int32 FPacingModel::FindPending(FName Kind, FName Asker) const
{
	for (int32 Index = 0; Index < Pending.Num(); ++Index)
	{
		if (Pending[Index].Kind == Kind && Pending[Index].Asker == Asker)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

float FPacingModel::GetHold(const FPacingKindRule& Rule) const
{
	float Hold = 0.f;
	if (Phase == EPacingPhase::Calm)
	{
		Hold = Rule.bInCalm ? 0.f : FMath::Max(1.f, GetCalmLeft());
	}
	else if (Phase == EPacingPhase::Crest)
	{
		Hold = Rule.bInCrest ? 0.f : PacingModelPrivate::RetrySeconds;
	}
	else if (GetIntensity() + Rule.Load > GetCeiling())
	{
		Hold = PacingModelPrivate::RetrySeconds;
	}
	if (const double* Last = LastByKind.Find(Rule.Kind))
	{
		Hold = FMath::Max(Hold, static_cast<float>(*Last + Rule.MinGapSeconds - Now));
	}
	return Hold;
}

float FPacingModel::GetWait(FName Kind, FName Asker)
{
	const FPacingKindRule* Rule = FindRule(Kind);
	if (!Rule)
	{
		return 0.f;
	}
	Pending.RemoveAll([this](const FPending& Entry) { return Entry.Expires < Now; });

	float Hold = GetHold(*Rule);
	if (Hold <= 0.f)
	{
		return 0.f;
	}
	int32 Index = FindPending(Kind, Asker);
	if (Index == INDEX_NONE)
	{
		FPending Entry;
		Entry.Kind = Kind;
		Entry.Asker = Asker;
		Entry.Since = Now;
		Index = Pending.Add(Entry);
	}
	if (Rule->MaxWaitSeconds > 0.f)
	{
		const float Left = static_cast<float>(Pending[Index].Since + Rule->MaxWaitSeconds - Now);
		// One overdue beat at a time.
		float Gap = static_cast<float>(LastOverdue + PacingModelPrivate::OverdueGapSeconds - Now);
		if (Phase == EPacingPhase::Calm)
		{
			// Even late, a short rest first.
			Gap = FMath::Max(Gap, FMath::Min(CalmLength, static_cast<float>(Tuning.CalmSeconds.X)) - PhaseTime);
		}
		if (Left <= 0.f && Gap <= 0.f)
		{
			return 0.f;
		}
		Hold = FMath::Min(Hold, FMath::Max(Left, Gap));
	}
	Hold = FMath::Max(1.f, Hold);
	Pending[Index].Expires = Now + Hold + PacingModelPrivate::PatienceSeconds;
	return Hold;
}

void FPacingModel::Report(FName Kind, FName Asker)
{
	const FPacingKindRule* Rule = FindRule(Kind);
	if (!Rule)
	{
		return;
	}
	const int32 Index = FindPending(Kind, Asker);
	if (Index != INDEX_NONE)
	{
		if (Rule->MaxWaitSeconds > 0.f && Now - Pending[Index].Since >= Rule->MaxWaitSeconds)
		{
			LastOverdue = Now;
		}
		Pending.RemoveAt(Index);
	}
	const double* Last = LastByKind.Find(Kind);
	if (Last && Now - *Last < Tuning.MergeSeconds)
	{
		return; // the same one, told twice
	}
	LastByKind.Add(Kind, Now);
	Load = FMath::Min(1.f, Load + Rule->Load);
	if (Rule->Load >= Tuning.HeavyLoad)
	{
		Silence = 0.f;
		NudgeLevel = 0;
	}
}

void FPacingModel::Relieve()
{
	if (Phase == EPacingPhase::Rising)
	{
		Enter(EPacingPhase::Calm, static_cast<float>(Tuning.CalmSeconds.X));
	}
}
