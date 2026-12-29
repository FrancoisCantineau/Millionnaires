#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuAccessibilityBridge.generated.h"

class FPauseMenuRows;
class USoundCueWidget;

/** The Accessibility page, first of the options, with an example of the sounds written on screen. */
UCLASS()
class PAUSEMENUACCESSIBILITYBRIDGE_API UPauseMenuAccessibilityBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void Gather(FPauseMenuRows& Rows);
	void HandlePage(FName Page);
	void ShowExample();
	void HideExample();

	UPROPERTY(Transient)
	TObjectPtr<USoundCueWidget> Example;
};
