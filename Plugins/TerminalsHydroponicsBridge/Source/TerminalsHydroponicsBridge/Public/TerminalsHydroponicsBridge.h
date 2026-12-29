#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalsHydroponicsBridge.generated.h"

class UTerminalCommandHandler;
class UTerminalSubsystem;

/** Registers the farm commands in the terminals. */
UCLASS()
class TERMINALSHYDROPONICSBRIDGE_API UTerminalsHydroponicsBridge : public UWorldSubsystem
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
