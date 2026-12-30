#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "EndingSubsystem.h"
#include "EndingWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;

/**
 * The epilogue: one paragraph at a time on black, then the title and what to do next. Keyboard, mouse or gamepad.
 * Used as is, it draws itself.
 *
 * Texts (Project Settings > Game Texts): Ending.Next, Ending.Next.Pad, Ending.GoOn, Ending.NewGame,
 * Ending.NewGame.Confirm, Ending.NewGame.Warning, Ending.NewGame.Error.
 */
UCLASS(Blueprintable)
class ENDINGS_API UEndingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Before AddToViewport. */
	void Start(const FEndingShow& InShow, bool bInOfferNewGame);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void BuildScreen();
	UTextBlock* AddText(int32 SizeOffset, const FLinearColor& Color, float SpaceAbove);
	UButton* AddButton(const FText& Text, TObjectPtr<UTextBlock>& OutLabel);
	bool IsLastPage() const { return PageIndex >= Content.Pages.Num(); }
	void Next();
	void ShowPage();

	UFUNCTION()
	void HandleGoOn();

	/** The first click only warns. */
	UFUNCTION()
	void HandleNewGame();

	FEndingShow Content;
	bool bOfferNewGame = false;
	bool bConfirming = false;
	int32 PageIndex = 0;
	float PageSeconds = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Column;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Paragraph;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Note;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> Buttons;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NewGameLabel;
};
