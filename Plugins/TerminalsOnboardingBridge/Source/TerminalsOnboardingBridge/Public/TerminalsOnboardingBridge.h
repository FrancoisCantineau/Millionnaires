#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalsOnboardingBridge.generated.h"

class UTerminalCommandHandler;
class UTerminalSubsystem;

/** Registers the guide commands in the terminals. */
UCLASS()
class TERMINALSONBOARDINGBRIDGE_API UTerminalsOnboardingBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TWeakObjectPtr<UTerminalSubsystem> BoundTerminals;

	UPROPERTY()
	TObjectPtr<UTerminalCommandHandler> Handler;
};
