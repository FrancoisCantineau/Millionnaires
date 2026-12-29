#include "SteadyCameraModifiers.h"

#include "AccessibilitySettings.h"
#include "Camera/CameraTypes.h"

// The engine runs the modifiers from the lowest priority number to the highest. Its shakes are at 127.

USteadyCameraBefore::USteadyCameraBefore()
{
	Priority = 1;
}

bool USteadyCameraBefore::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ModifyCamera(DeltaTime, InOutPOV);
	Location = InOutPOV.Location;
	Rotation = InOutPOV.Rotation;
	FieldOfView = InOutPOV.FOV;
	bFilled = true;
	return false; // the next modifiers run too
}

USteadyCameraAfter::USteadyCameraAfter()
{
	Priority = 254;
}

bool USteadyCameraAfter::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ModifyCamera(DeltaTime, InOutPOV);
	USteadyCameraBefore* Steady = Before.Get();
	if (!Steady || !Steady->bFilled)
	{
		return false;
	}
	Steady->bFilled = false;
	const float Shake = FMath::Clamp(GetDefault<UAccessibilityPreferences>()->CameraShake, 0.f, 1.f);
	InOutPOV.Location = FMath::Lerp(Steady->Location, InOutPOV.Location, Shake);
	InOutPOV.Rotation = Steady->Rotation + (InOutPOV.Rotation - Steady->Rotation).GetNormalized() * Shake;
	InOutPOV.FOV = FMath::Lerp(Steady->FieldOfView, InOutPOV.FOV, Shake);
	return false;
}
