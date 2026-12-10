#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalBuiltinHandlers.generated.h"

/** Terminal.Command.Lock / Unlock / ToggleLock: the linked actor (ILockableInterface). */
UCLASS()
class UTerminalLockHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalLockHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
};

/** Terminal.Command.CallFunction: a Blueprint function without parameters on the linked actor. */
UCLASS()
class UTerminalFunctionHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalFunctionHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
};

/** Terminal.Command.PublishEvent (Target on the bus) and Terminal.Command.Learn (teaches Target). */
UCLASS()
class UTerminalEventHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalEventHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
};
