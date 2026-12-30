#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TerminalsShortcutsBridge.generated.h"

class UTerminalCommandHandler;
class UTerminalSubsystem;

/** Registers the shortcut commands in the terminals. */
UCLASS()
class TERMINALSSHORTCUTSBRIDGE_API UTerminalsShortcutsBridge : public UWorldSubsystem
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
