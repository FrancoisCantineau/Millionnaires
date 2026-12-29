#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalStoryHandler.generated.h"

/** Terminal.Command.Story.*: the file of the story. */
UCLASS()
class STORYTERMINALSBRIDGE_API UTerminalStoryHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalStoryHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
