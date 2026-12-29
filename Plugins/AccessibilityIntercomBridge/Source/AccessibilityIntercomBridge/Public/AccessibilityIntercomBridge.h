#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AccessibilityIntercomBridge.generated.h"

/**
 * Tells the sounds written on screen that a console rings (sound "intercom_ring"), as long as it does. The
 * events of a call cannot do it: they carry the place of the caller, which the ring does not tell.
 */
UCLASS()
class ACCESSIBILITYINTERCOMBRIDGE_API UAccessibilityIntercomBridge : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	float Countdown = 0.f;
};
