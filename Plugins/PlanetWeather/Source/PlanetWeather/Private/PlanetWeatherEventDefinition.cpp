#include "PlanetWeatherEventDefinition.h"

#include "Curves/CurveFloat.h"

float UPlanetWeatherEventDefinition::GetEffectAmount(FGameplayTag Effect) const
{
	float Total = 0.f;
	for (const FPlanetWeatherEffect& Entry : Effects)
	{
		if (Entry.Effect.IsValid() && Entry.Effect.MatchesTagExact(Effect))
		{
			Total += Entry.Amount;
		}
	}
	return FMath::Clamp(Total, 0.f, 1.f);
}

float UPlanetWeatherEventDefinition::EvaluateEnvelope(float T01) const
{
	if (T01 <= 0.f || T01 >= 1.f)
	{
		return 0.f;
	}
	if (Envelope)
	{
		return FMath::Clamp(Envelope->GetFloatValue(T01), 0.f, 1.f);
	}
	if (RampInFraction > KINDA_SMALL_NUMBER && T01 < RampInFraction)
	{
		// Smooth start: an S curve instead of a straight line.
		return FMath::SmoothStep(0.f, 1.f, T01 / RampInFraction);
	}
	const float FadeStart = 1.f - RampOutFraction;
	if (RampOutFraction > KINDA_SMALL_NUMBER && T01 > FadeStart)
	{
		return 1.f - FMath::SmoothStep(0.f, 1.f, (T01 - FadeStart) / RampOutFraction);
	}
	return 1.f;
}
