#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OnboardingDispatchBridge.generated.h"

/** Makes sure a crew mission is on the Dispatch board when the tutorial talks about it (Project Settings > Onboarding - Dispatch). */
UCLASS()
class ONBOARDINGDISPATCHBRIDGE_API UOnboardingDispatchBridge : public UWorldSubsystem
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
