#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TerminalScreenWidget.generated.h"

class UTerminalSession;
class UTerminalView;

/**
 * The screen of a terminal actor: one Terminal View filling it. Make a Widget Blueprint from it
 * to add a frame, a logo or stickers around the view (name the view "View").
 */
UCLASS(meta = (DisplayName = "Terminal Screen"))
class TERMINALS_API UTerminalScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void SetSession(UTerminalSession* InSession);

	UFUNCTION(BlueprintPure, Category = "Terminal")
	UTerminalSession* GetSession() const { return Session; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal", meta = (BindWidgetOptional))
	TObjectPtr<UTerminalView> View;

	UPROPERTY(Transient)
	TObjectPtr<UTerminalSession> Session;
};
