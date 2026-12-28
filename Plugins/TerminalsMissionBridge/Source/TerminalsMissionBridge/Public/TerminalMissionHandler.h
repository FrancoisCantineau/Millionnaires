#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalMissionHandler.generated.h"

/** Terminal.Command.Mission.*: see the waiting missions, take one, read the objectives of the running one. */
UCLASS()
class TERMINALSMISSIONBRIDGE_API UTerminalMissionHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalMissionHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
