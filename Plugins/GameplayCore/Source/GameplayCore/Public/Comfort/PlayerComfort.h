#pragma once

#include "CoreMinimal.h"

/**
 * What the player asked for to be comfortable, for every plugin that makes light flash or plays a sound that matters. Whoever offers the
 * option sets it; nobody does = everything as it was made.
 *
 *   Light->SetIntensity(PlayerComfort::SoftenFlash(Dimmed, Full));
 */
class AActor;
class USoundBase;

/** Source played Sound, at Location. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnImportantSound, const AActor& /*Source*/, const USoundBase& /*Sound*/, const FVector& /*Location*/);

namespace PlayerComfort
{
	/** 1 = flashes as they were made, 0 = none. */
	GAMEPLAYCORE_API float GetFlashScale();
	GAMEPLAYCORE_API void SetFlashScale(float Scale);

	/** Value for a moment, Steady the rest of the time: brought closer to Steady for players who asked for fewer flashes. */
	GAMEPLAYCORE_API float SoftenFlash(float Value, float Steady);

	/** Blinks per second, kept under one a second for them. */
	GAMEPLAYCORE_API float SoftenBlinkRate(float PerSecond);

	/** Call it where a plugin plays a sound the player must not miss, so that it can be written on screen for
	 *  those who do not hear it. */
	GAMEPLAYCORE_API void ReportSound(const AActor* Source, const USoundBase* Sound);
	GAMEPLAYCORE_API FOnImportantSound& OnImportantSound();
}
