#include "Comfort/PlayerComfort.h"

#include "GameFramework/Actor.h"
#include "Sound/SoundBase.h"

namespace PlayerComfort
{
	static float FlashScale = 1.f;

	float GetFlashScale()
	{
		return FlashScale;
	}

	void SetFlashScale(float Scale)
	{
		FlashScale = FMath::Clamp(Scale, 0.f, 1.f);
	}

	float SoftenFlash(float Value, float Steady)
	{
		return FMath::Lerp(Steady, Value, FlashScale);
	}

	float SoftenBlinkRate(float PerSecond)
	{
		return FlashScale < 1.f ? FMath::Min(PerSecond, 1.f) : PerSecond;
	}

	FOnImportantSound& OnImportantSound()
	{
		static FOnImportantSound Delegate;
		return Delegate;
	}

	void ReportSound(const AActor* Source, const USoundBase* Sound)
	{
		if (Source && Sound)
		{
			OnImportantSound().Broadcast(*Source, *Sound, Source->GetActorLocation());
		}
	}
}
