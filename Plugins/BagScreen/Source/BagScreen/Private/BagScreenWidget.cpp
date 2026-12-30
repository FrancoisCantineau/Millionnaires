#include "BagScreenWidget.h"

#include "BagScreenSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "Input/PlayerDevice.h"
#include "ItemDefinition.h"
#include "Styling/CoreStyle.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "BagScreen"

namespace BagScreenWidgetPrivate
{
	// Same colours as the pause menu.
	const FLinearColor PanelColor(0.004f, 0.005f, 0.007f, 0.92f);
	const FLinearColor TextColor(0.80f, 0.82f, 0.78f);
	const FLinearColor DimColor(0.40f, 0.41f, 0.42f);
	const FLinearColor OffColor(0.20f, 0.21f, 0.22f);
	const FLinearColor NoticeColor(0.95f, 0.70f, 0.35f);
	const FLinearColor SelectedColor(0.16f, 0.14f, 0.09f, 1.f);
	constexpr float ListWidth = 460.f;
	constexpr float DetailsWidth = 400.f;
	constexpr float IconSize = 96.f;
	constexpr float WheelStep = 70.f;
	/** What is carried changes without the screen (rounds, food going bad, a loaded weapon). */
	constexpr float SecondsBetweenRefreshes = 0.25f;
	constexpr float DeafAfterChange = 0.35f;

	static bool IsUnder(const UWidget* Widget, const FVector2D& ScreenPosition)
	{
		return Widget && Widget->GetCachedGeometry().IsUnderLocation(ScreenPosition);
	}

	static void AddRow(UVerticalBox& Box, UWidget& Child, const FMargin& Space, bool bFill = false)
	{
		if (UVerticalBoxSlot* ChildSlot = Box.AddChildToVerticalBox(&Child))
		{
			ChildSlot->SetPadding(Space);
			ChildSlot->SetHorizontalAlignment(HAlign_Fill);
			if (bFill)
			{
				ChildSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}
		}
	}
}

void UBagScreenWidget::Start(UBagScreenSubsystem* InBag)
{
	Bag = InBag;
}

// ---- Layout ----

UTextBlock* UBagScreenWidget::MakeText(int32 Size, const FLinearColor& Color, bool bWrap) const
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), Size));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetAutoWrapText(bWrap);
	return Block;
}

TSharedRef<SWidget> UBagScreenWidget::RebuildWidget()
{
	using namespace BagScreenWidgetPrivate;
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		// Covers the screen without a colour and gets every mouse event; nothing above it does.
		UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Root"));
		Root->SetBrushColor(FLinearColor::Transparent);
		Root->SetPadding(FMargin(0.f));
		Root->SetHorizontalAlignment(HAlign_Left);
		Root->SetVerticalAlignment(VAlign_Fill);
		Root->SetVisibility(ESlateVisibility::Visible);
		WidgetTree->RootWidget = Root;

		UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
		Panel->SetBrushColor(PanelColor);
		Panel->SetPadding(FMargin(70.f, 80.f, 50.f, 44.f));
		Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
		Root->SetContent(Panel);

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Panel->SetContent(Column);
		UTextBlock* Title = MakeText(34, TextColor);
		Title->SetText(GameText::Get(TEXT("Bag.Title"), LOCTEXT("Title", "BAG")));
		AddRow(*Column, *Title, FMargin(16.f, 0.f, 0.f, 4.f));
		RoomText = MakeText(14, DimColor);
		AddRow(*Column, *RoomText, FMargin(16.f, 0.f, 0.f, 24.f));

		UHorizontalBox* Middle = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddRow(*Column, *Middle, FMargin(0.f), true);

		USizeBox* ListBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ListBox->SetWidthOverride(ListWidth);
		List = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("List"));
		ListBox->SetContent(List);
		Middle->AddChildToHorizontalBox(ListBox);

		USizeBox* DetailsBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		DetailsBox->SetWidthOverride(DetailsWidth);
		if (UHorizontalBoxSlot* DetailsSlot = Middle->AddChildToHorizontalBox(DetailsBox))
		{
			DetailsSlot->SetPadding(FMargin(36.f, 0.f, 0.f, 0.f));
		}
		UVerticalBox* Details = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		DetailsBox->SetContent(Details);
		USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		IconBox->SetWidthOverride(IconSize);
		IconBox->SetHeightOverride(IconSize);
		Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetVisibility(ESlateVisibility::Collapsed);
		IconBox->SetContent(Icon);
		if (UVerticalBoxSlot* IconSlot = Details->AddChildToVerticalBox(IconBox))
		{
			IconSlot->SetHorizontalAlignment(HAlign_Left);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}
		NameText = MakeText(22, TextColor, true);
		AddRow(*Details, *NameText, FMargin(0.f, 0.f, 0.f, 8.f));
		DescriptionText = MakeText(14, DimColor, true);
		AddRow(*Details, *DescriptionText, FMargin(0.f, 0.f, 0.f, 24.f));
		ActionBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		AddRow(*Details, *ActionBox, FMargin(0.f));

		MessageText = MakeText(14, NoticeColor, true);
		AddRow(*Column, *MessageText, FMargin(16.f, 18.f, 0.f, 18.f));
		HintText = MakeText(12, DimColor);
		AddRow(*Column, *HintText, FMargin(16.f, 0.f, 0.f, 0.f));

		Refresh();
	}
	return Super::RebuildWidget();
}

void UBagScreenWidget::BuildRows()
{
	using namespace BagScreenWidgetPrivate;
	if (Rows.Num() == Entries.Num())
	{
		return; // only the texts change
	}
	Rows.Reset();
	List->ClearChildren();
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		FBagRowView& Row = Rows.AddDefaulted_GetRef();
		Row.Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Plate->SetPadding(FMargin(16.f, 9.f));
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row.Plate->SetContent(Line);
		Row.Name = MakeText(18, TextColor);
		if (UHorizontalBoxSlot* NameSlot = Line->AddChildToHorizontalBox(Row.Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetVerticalAlignment(VAlign_Center);
		}
		Row.Note = MakeText(14, DimColor);
		if (UHorizontalBoxSlot* NoteSlot = Line->AddChildToHorizontalBox(Row.Note))
		{
			NoteSlot->SetVerticalAlignment(VAlign_Center);
			NoteSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
		}
		if (UScrollBoxSlot* PlateSlot = Cast<UScrollBoxSlot>(List->AddChild(Row.Plate)))
		{
			PlateSlot->SetHorizontalAlignment(HAlign_Fill);
			PlateSlot->SetPadding(FMargin(0.f, 1.f));
		}
	}
}

void UBagScreenWidget::BuildActions()
{
	using namespace BagScreenWidgetPrivate;
	const FBagEntry* Entry = GetSelectedEntry();
	if (ActionPlates.Num() == (Entry ? Entry->Actions.Num() : 0))
	{
		return;
	}
	ActionPlates.Reset();
	ActionTexts.Reset();
	ActionBox->ClearChildren();
	for (int32 Index = 0; Entry && Index < Entry->Actions.Num(); ++Index)
	{
		UBorder* Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Plate->SetPadding(FMargin(16.f, 8.f));
		UTextBlock* Label = MakeText(16, TextColor);
		Plate->SetContent(Label);
		AddRow(*ActionBox, *Plate, FMargin(0.f, 1.f));
		ActionPlates.Add(Plate);
		ActionTexts.Add(Label);
	}
}

void UBagScreenWidget::UpdateTexts()
{
	using namespace BagScreenWidgetPrivate;
	const APawn* User = Bag.IsValid() ? Bag->GetUser() : nullptr;
	if (User)
	{
		int32 Used = 0;
		int32 Total = 0;
		UBagScreenSubsystem::CountSlots(*User, Used, Total);
		RoomText->SetText(FText::Format(GameText::Get(TEXT("Bag.Room"), LOCTEXT("Room", "{0} of {1} slots taken")), FText::AsNumber(Used), FText::AsNumber(Total)));
	}
	for (int32 Index = 0; Index < Rows.Num() && Index < Entries.Num(); ++Index)
	{
		Rows[Index].Plate->SetBrushColor(Index == Selected ? SelectedColor : FLinearColor::Transparent);
		Rows[Index].Name->SetText(Entries[Index].Name);
		Rows[Index].Note->SetText(Entries[Index].Note);
	}

	const FBagEntry* Entry = GetSelectedEntry();
	const UItemDefinition* Item = Entry ? Entry->Item.Get() : nullptr;
	UTexture2D* Picture = Item ? Item->Icon.Get() : nullptr;
	Icon->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Picture)
	{
		Icon->SetBrushFromTexture(Picture);
	}
	NameText->SetText(Entry ? Entry->Name : GameText::Get(TEXT("Bag.Empty"), LOCTEXT("Empty", "Nothing in it.")));
	DescriptionText->SetText(Entry ? Entry->Description : FText::GetEmpty());

	FText Why;
	for (int32 Index = 0; Entry && Index < ActionPlates.Num() && Index < Entry->Actions.Num(); ++Index)
	{
		const FBagAction& Action = Entry->Actions[Index];
		ActionPlates[Index]->SetBrushColor(Index == SelectedAction ? SelectedColor : FLinearColor::Transparent);
		ActionTexts[Index]->SetText(Action.Label);
		ActionTexts[Index]->SetColorAndOpacity(FSlateColor(Action.bEnabled ? TextColor : OffColor));
		if (Index == SelectedAction && !Action.bEnabled)
		{
			Why = Action.Help;
		}
	}
	MessageText->SetText(Message.IsEmpty() ? Why : Message);
	HintText->SetText(PlayerDevice::IsUsingGamepad()
		? FText::Format(GameText::Get(TEXT("Bag.Hint.Pad"), LOCTEXT("HintPad", "Left, right: what to do    {0}: do it    {1}: close    Time goes on")),
			PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Bottom), PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Right))
		: GameText::Get(TEXT("Bag.Hint"), LOCTEXT("Hint", "Arrows: choose    Enter: do it    Escape: close    Time goes on")));
}

// ---- Content ----

void UBagScreenWidget::Refresh()
{
	RefreshSeconds = 0.f;
	APawn* User = Bag.IsValid() ? Bag->GetUser() : nullptr;
	if (!User || !List)
	{
		return;
	}
	const TArray<FBagEntry> Old = MoveTemp(Entries);
	Entries = Bag->GatherEntries(*User);

	// The selection stays on the same thing, wherever it is now; else at the same place in the list.
	const bool bHadSelection = Old.IsValidIndex(Selected);
	const int32 Found = bHadSelection ? Entries.IndexOfByPredicate([&](const FBagEntry& Entry) { return Entry.IsSameAs(Old[Selected]); }) : INDEX_NONE;
	const FName OldAction = bHadSelection && Old[Selected].Actions.IsValidIndex(SelectedAction) ? Old[Selected].Actions[SelectedAction].Id : NAME_None;
	if (Found != INDEX_NONE)
	{
		Selected = Found;
		SelectedAction = FMath::Max(0, Entries[Found].Actions.IndexOfByPredicate([OldAction](const FBagAction& Action) { return Action.Id == OldAction; }));
	}
	else
	{
		Selected = Entries.IsEmpty() ? INDEX_NONE : FMath::Clamp(Selected, 0, Entries.Num() - 1);
		SelectedAction = 0;
		DeafSeconds = bHadSelection ? BagScreenWidgetPrivate::DeafAfterChange : 0.f;
	}

	BuildRows();
	BuildActions();
	UpdateTexts();
}

void UBagScreenWidget::Select(int32 Index)
{
	if (!Entries.IsValidIndex(Index))
	{
		return;
	}
	if (Index != Selected)
	{
		Selected = Index;
		SelectedAction = 0;
		Message = FText::GetEmpty();
		BuildActions();
	}
	if (List && Rows.IsValidIndex(Index))
	{
		List->ScrollWidgetIntoView(Rows[Index].Plate, /*AnimateScroll*/ false);
	}
	UpdateTexts();
}

void UBagScreenWidget::SelectAction(int32 Index)
{
	const FBagEntry* Entry = GetSelectedEntry();
	if (Entry && Entry->Actions.IsValidIndex(Index))
	{
		SelectedAction = Index;
		Message = FText::GetEmpty();
		UpdateTexts();
	}
}

void UBagScreenWidget::Confirm()
{
	const FBagEntry* Entry = GetSelectedEntry();
	if (!Entry || !Entry->Actions.IsValidIndex(SelectedAction) || DeafSeconds > 0.f)
	{
		return;
	}
	const FBagEntry Copy = *Entry; // doing it can change the list
	Message = UBagScreenSubsystem::Perform(Copy, Copy.Actions[SelectedAction].Id);
	Refresh();
}

void UBagScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	DeafSeconds = FMath::Max(0.f, DeafSeconds - InDeltaTime);
	if (!Bag.IsValid())
	{
		return;
	}
	if (!Bag->GetUser())
	{
		Bag->Close(); // another body, or none
		return;
	}
	RefreshSeconds += InDeltaTime;
	if (RefreshSeconds >= BagScreenWidgetPrivate::SecondsBetweenRefreshes)
	{
		Refresh();
	}
}

// ---- Input ----

bool UBagScreenWidget::IsCloseKey(const FKey& Key) const
{
	return Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || (Bag.IsValid() && Bag->IsOpenKey(Key));
}

FReply UBagScreenWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const int32 Count = Entries.Num();
	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		Select(Count > 0 ? (Selected + Count - 1) % Count : INDEX_NONE);
	}
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		Select(Count > 0 ? (Selected + 1) % Count : INDEX_NONE);
	}
	else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left)
	{
		SelectAction(SelectedAction - 1);
	}
	else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right)
	{
		SelectAction(SelectedAction + 1);
	}
	else if (InKeyEvent.IsRepeat())
	{
		return FReply::Handled(); // the key that opened the bag, still held
	}
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		Confirm();
	}
	else if (IsCloseKey(Key))
	{
		KeyToRelease = Key;
	}
	return FReply::Handled();
}

FReply UBagScreenWidget::NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Not when it goes down: still held, it would open the bag again, or make the player crouch.
	if (KeyToRelease.IsValid() && InKeyEvent.GetKey() == KeyToRelease && Bag.IsValid())
	{
		Bag->Close();
	}
	return FReply::Handled();
}

FReply UBagScreenWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	using namespace BagScreenWidgetPrivate;
	// The keyboard stays here wherever the click lands.
	const FReply Reply = FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse);
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Reply;
	}
	const FVector2D Position = FVector2D(InMouseEvent.GetScreenSpacePosition());
	for (int32 Index = 0; Index < ActionPlates.Num(); ++Index)
	{
		if (IsUnder(ActionPlates[Index], Position))
		{
			SelectAction(Index);
			Confirm();
			return Reply;
		}
	}
	// The rows scrolled out of the list keep a geometry.
	if (IsUnder(List, Position))
	{
		const int32 Row = Rows.IndexOfByPredicate([&Position](const FBagRowView& View) { return IsUnder(View.Plate, Position); });
		Select(Row);
	}
	return Reply;
}

FReply UBagScreenWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Two quick clicks are two clicks.
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UBagScreenWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (List)
	{
		List->SetScrollOffset(FMath::Clamp(List->GetScrollOffset() - InMouseEvent.GetWheelDelta() * BagScreenWidgetPrivate::WheelStep, 0.f, List->GetScrollOffsetOfEnd()));
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
