#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuOnboardingBridge.generated.h"

class FPauseMenuRows;

/** The options of the tutorial, and the menu as a lesson. */
UCLASS()
class PAUSEMENUONBOARDINGBRIDGE_API UPauseMenuOnboardingBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	void Gather(FPauseMenuRows& Rows);
	void HandlePageShown(FName Page);
};
