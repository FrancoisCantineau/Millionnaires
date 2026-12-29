#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "SteadyCameraModifiers.generated.h"

/** Runs before the camera shakes: remembers where the camera would be without them. */
UCLASS()
class ACCESSIBILITY_API USteadyCameraBefore : public UCameraModifier
{
	GENERATED_BODY()

public:
	USteadyCameraBefore();
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	float FieldOfView = 90.f;
	bool bFilled = false;
};

/** Runs after them: brings the camera back towards that place, as much as the player asked. */
UCLASS()
class ACCESSIBILITY_API USteadyCameraAfter : public UCameraModifier
{
	GENERATED_BODY()

public:
	USteadyCameraAfter();
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	TWeakObjectPtr<USteadyCameraBefore> Before;
};
