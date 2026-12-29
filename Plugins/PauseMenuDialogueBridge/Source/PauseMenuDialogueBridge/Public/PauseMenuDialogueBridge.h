#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuDialogueBridge.generated.h"

class FPauseMenuRows;
class UCommsSubtitleWidget;

/** The subtitles in the options, and an example of them while the page is open. */
UCLASS()
class PAUSEMENUDIALOGUEBRIDGE_API UPauseMenuDialogueBridge : public UWorldSubsystem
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
	TObjectPtr<UCommsSubtitleWidget> Example;
};
