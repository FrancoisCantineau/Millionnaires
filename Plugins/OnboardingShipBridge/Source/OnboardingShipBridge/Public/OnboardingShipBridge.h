#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OnboardingShipBridge.generated.h"

/** Makes the scenario cues of Onboarding act on the ship: power cuts and missions (Project Settings > Onboarding - Ship). */
UCLASS()
class ONBOARDINGSHIPBRIDGE_API UOnboardingShipBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleCue(FName Cue) const;

	FDelegateHandle CueHandle;
};
