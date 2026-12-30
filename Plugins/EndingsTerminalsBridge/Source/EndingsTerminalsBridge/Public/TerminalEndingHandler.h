#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalEndingHandler.generated.h"

/** Terminal.Command.Ending.*: the final decision. */
UCLASS()
class ENDINGSTERMINALSBRIDGE_API UTerminalEndingHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalEndingHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
