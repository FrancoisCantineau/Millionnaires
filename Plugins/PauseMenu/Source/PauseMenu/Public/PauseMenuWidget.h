#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PauseMenuTypes.h"
#include "PauseMenuWidget.generated.h"

class UBorder;
class UHorizontalBoxSlot;
class UPauseMenuSubsystem;
class UScrollBox;
class UTextBlock;

/** The widgets of one row. */
USTRUCT()
struct PAUSEMENU_API FPauseMenuRowView
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Plate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Value;

	/** Sliders only. */
	UPROPERTY(Transient)
	TObjectPtr<UWidget> Track;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> Filled;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> Rest;
};

/**
 * Draws the pages of the pause menu and handles the mouse, the keyboard and the gamepad itself: the rows
 * are plain texts, so all three move the same selection. The left of the screen; the game stays visible
 * on the right, to judge the view and the brightness.
 *
 * Another look: subclass it and point Project Settings > Pause Menu > Widget Class to it.
 */
UCLASS()
class PAUSEMENU_API UPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Before it goes on screen. */
	void Start(UPauseMenuSubsystem* InMenu, FName RootPage);

	FName GetPage() const { return Pages.Num() > 0 ? Pages.Last().Id : NAME_None; }

	void MarkVideoSettled() { bVideoSettled = true; }
	bool IsVideoSettled() const { return bVideoSettled; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	/** A page of the way in, with what was selected on it. */
	struct FOpenPage
	{
		FName Id;
		int32 Selected = INDEX_NONE;
	};

	void OpenPage(FName Page);
	void GoBack();
	/** Reads the page again. The rows are only made anew when they are not the same ones. */
	void Refresh(bool bForceRebuild);
	void BuildRows();
	void UpdateRows();

	void Select(int32 Index, bool bScroll);
	void MoveSelection(int32 Direction);
	bool CanSelect(int32 Index) const;
	FPauseMenuRow* GetSelectedRow();
	int32 GetRowAt(const FVector2D& ScreenPosition) const;

	/** Enter, a click. */
	void Activate();
	/** Left, right. */
	void Adjust(int32 Direction);
	void SetSliderAt(const FVector2D& ScreenPosition);
	void SetValue(float Value);
	/** The next key goes to the selected action. */
	void ListenForKey();
	void TakeKey(const FKey& Key);

	FText GetValueText(const FPauseMenuRow& Row, bool bListening) const;
	UTextBlock* MakeText(const FText& Text, int32 Size, const FLinearColor& Color) const;

	TWeakObjectPtr<UPauseMenuSubsystem> Menu;
	TArray<FOpenPage> Pages;
	FPauseMenuPageContent Content;

	UPROPERTY(Transient)
	TArray<FPauseMenuRowView> Views;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BodyText;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> List;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HelpText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;

	bool bListeningForKey = false;
	bool bDragging = false;
	bool bVideoSettled = true;
	float VideoSecondsLeft = 0.f;
};
