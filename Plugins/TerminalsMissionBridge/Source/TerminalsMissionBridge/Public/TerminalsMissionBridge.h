#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalsMissionBridge.generated.h"

class UTerminalCommandHandler;
class UTerminalSubsystem;

/** Registers the mission commands in the terminals: the control room dashboard. */
UCLASS()
class TERMINALSMISSIONBRIDGE_API UTerminalsMissionBridge : public UWorldSubsystem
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
