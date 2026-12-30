#pragma once

#include "CoreMinimal.h"
#include "BagScreenTypes.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "BagScreenWidget.generated.h"

class UBagScreenSubsystem;
class UBorder;
class UImage;
class UScrollBox;
class UTextBlock;
class UVerticalBox;

/** The widgets of one line of the list. */
USTRUCT()
struct BAGSCREEN_API FBagRowView
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Plate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Name;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Note;
};

/**
 * Draws the bag and handles the mouse, the keyboard and the gamepad itself: up and down choose the thing, left and
 * right what to do with it. On the left of the screen; the ship stays visible on the right, where danger comes from.
 *
 * Another look: subclass it and point Project Settings > Bag Screen > Widget Class to it.
 */
UCLASS()
class BAGSCREEN_API UBagScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Before it goes on screen. */
	void Start(UBagScreenSubsystem* InBag);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void Refresh();
	void BuildRows();
	void BuildActions();
	void UpdateTexts();

	void Select(int32 Index);
	void SelectAction(int32 Index);
	void Confirm();
	bool IsCloseKey(const FKey& Key) const;

	UTextBlock* MakeText(int32 Size, const FLinearColor& Color, bool bWrap = false) const;
	const FBagEntry* GetSelectedEntry() const { return Entries.IsValidIndex(Selected) ? &Entries[Selected] : nullptr; }

	TWeakObjectPtr<UBagScreenSubsystem> Bag;
	TArray<FBagEntry> Entries;
	int32 Selected = INDEX_NONE;
	/** Kept from one thing to the next only while the same one is selected. */
	int32 SelectedAction = 0;
	FText Message;
	/** Closes the bag when it comes up. */
	FKey KeyToRelease;
	float RefreshSeconds = 0.f;
	/** The thing selected has gone and another took its place: the same press repeated must not reach it. */
	float DeafSeconds = 0.f;

	UPROPERTY(Transient)
	TArray<FBagRowView> Rows;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> ActionPlates;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ActionTexts;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RoomText;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> List;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Icon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ActionBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;
};
