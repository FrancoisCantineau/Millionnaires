#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalShortcutHandler.generated.h"

/** Terminal.Command.Shortcut.*: the shortcuts the player knows, and how to open them. */
UCLASS()
class TERMINALSSHORTCUTSBRIDGE_API UTerminalShortcutHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalShortcutHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
