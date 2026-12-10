#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "TerminalView.generated.h"

class STerminalScreen;
class UTerminalSession;

/** UMG widget drawing a terminal session with the CRT look (put it in your own screen layout). */
UCLASS(meta = (DisplayName = "Terminal View"))
class TERMINALS_API UTerminalView : public UWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void SetSession(UTerminalSession* InSession);

	UFUNCTION(BlueprintPure, Category = "Terminal")
	UTerminalSession* GetSession() const { return Session; }

	/** Asks for a new frame (the CRT animates all the time). */
	void InvalidateScreen();

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(Transient)
	TObjectPtr<UTerminalSession> Session;

	TSharedPtr<STerminalScreen> MyScreen;
};
