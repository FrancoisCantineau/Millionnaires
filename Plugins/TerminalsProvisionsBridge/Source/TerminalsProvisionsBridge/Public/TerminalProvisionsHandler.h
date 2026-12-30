#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalProvisionsHandler.generated.h"

/** The commands of TerminalsProvisionsBridgeTags.h. */
UCLASS()
class TERMINALSPROVISIONSBRIDGE_API UTerminalProvisionsHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalProvisionsHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
