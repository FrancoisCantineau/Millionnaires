#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalHydroponicsHandler.generated.h"

/** The commands of TerminalsHydroponicsBridgeTags.h. */
UCLASS()
class TERMINALSHYDROPONICSBRIDGE_API UTerminalHydroponicsHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalHydroponicsHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual FTerminalCommandStatus GetStatus_Implementation(const FTerminalCommandContext& Context) const override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
