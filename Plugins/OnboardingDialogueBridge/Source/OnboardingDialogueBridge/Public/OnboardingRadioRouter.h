#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OnboardingRadioRouter.generated.h"

struct FOnboardingLine;

/** Sends onboarding lines to the world's radio (UCommsSubsystem). Starts by itself with the bridge. */
UCLASS()
class ONBOARDINGDIALOGUEBRIDGE_API UOnboardingRadioRouter : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	bool Route(const FOnboardingLine& Line) const;
};
