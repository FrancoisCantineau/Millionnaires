#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuGamepadBridge.generated.h"

class FPauseMenuRows;

/** Offers the buttons of the gamepad on the page of the keys, and its choices on the Controls page. */
UCLASS()
class PAUSEMENUGAMEPADBRIDGE_API UPauseMenuGamepadBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void Gather(FPauseMenuRows& Rows);
};
