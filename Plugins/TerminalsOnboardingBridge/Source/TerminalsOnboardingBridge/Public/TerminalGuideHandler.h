#pragma once

#include "CoreMinimal.h"
#include "TerminalCommandHandler.h"
#include "TerminalGuideHandler.generated.h"

/** The commands of TerminalsOnboardingBridgeTags.h. */
UCLASS()
class TERMINALSONBOARDINGBRIDGE_API UTerminalGuideHandler : public UTerminalCommandHandler
{
	GENERATED_BODY()

public:
	UTerminalGuideHandler();
	virtual FTerminalCommandResult Execute_Implementation(const FTerminalCommandContext& Context) override;
	virtual TArray<FTerminalEntry> GetListEntries_Implementation(const FTerminalCommandContext& Context) const override;
};
