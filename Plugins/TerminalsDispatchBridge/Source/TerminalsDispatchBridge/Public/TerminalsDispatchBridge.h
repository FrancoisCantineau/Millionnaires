#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalsDispatchBridge.generated.h"

class UTerminalCommandHandler;
class UTerminalSubsystem;

/** Registers the Dispatch commands in the terminals: send the crew from the control room. */
UCLASS()
class TERMINALSDISPATCHBRIDGE_API UTerminalsDispatchBridge : public UWorldSubsystem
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
	TArray<TObjectPtr<UTerminalCommandHandler>> Handlers;
};
