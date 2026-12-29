#pragma once

// Shared by the DispatchSubsystem*.cpp files (UDispatchSubsystem is split by topic).

#include "CoreMinimal.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Math/RandomStream.h"

namespace DispatchPrivate
{
	inline constexpr float Epsilon = KINDA_SMALL_NUMBER;
	/** Finished missions stay visible this long (map highlight, UI) before being dropped. */
	inline constexpr double FinishedMissionLingerSec = 20.0;
	/** Crew healing / stress recovery is integrated at this step. */
	inline constexpr float CrewTickStepSec = 1.f;
	inline constexpr int32 MaxMissionLog = 60;
	/** Last lines of the mission's log kept in its report (and in the save). */
	inline constexpr int32 MaxReportLog = 8;

	inline float RandIn(FRandomStream& Rng, float A, float B)
	{
		const float Lo = FMath::Min(A, B);
		const float Hi = FMath::Max(A, B);
		return FMath::IsNearlyEqual(Lo, Hi) ? Lo : Rng.FRandRange(Lo, Hi);
	}

	inline float OutcomeHaulMultiplier(EDispatchMissionOutcome Outcome, const UDispatchSettings* Settings)
	{
		switch (Outcome)
		{
		case EDispatchMissionOutcome::Success: return 1.f;
		case EDispatchMissionOutcome::Partial: return Settings->PartialHaulMultiplier;
		default: return 0.f;
		}
	}
}
