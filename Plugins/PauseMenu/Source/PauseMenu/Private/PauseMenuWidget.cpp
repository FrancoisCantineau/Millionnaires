#include "PauseMenuWidget.h"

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
#include "Input/PlayerDevice.h"
#include "PauseMenuKeys.h"
#include "PauseMenuSettings.h"
#include "PauseMenuSubsystem.h"
#include "Styling/CoreStyle.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenu"

namespace PauseMenuWidgetPrivate
{
	const FLinearColor ShadeColor(0.f, 0.f, 0.f, 0.3f);
	const FLinearColor PanelColor(0.004f, 0.005f, 0.007f, 0.94f);
	const FLinearColor TextColor(0.80f, 0.82f, 0.78f);
	const FLinearColor DimColor(0.40f, 0.41f, 0.42f);
	const FLinearColor OffColor(0.20f, 0.21f, 0.22f);
	const FLinearColor NoticeColor(0.95f, 0.70f, 0.35f);
	const FLinearColor SelectedColor(0.16f, 0.14f, 0.09f, 1.f);
	constexpr float PanelWidth = 860.f;
	constexpr float TrackWidth = 190.f;
	constexpr float WheelStep = 70.f;

	static bool IsAcceptKey(const FKey& Key) { return Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom; }
	static bool IsBackKey(const FKey& Key) { return Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right; }

	static FText GetKeyName(const FPauseMenuRow& Row)
	{
		const FKey Key = Row.GetKey();
		// The engine's long names are better for a keyboard ("Left Shift"), not for a gamepad.
		return Key.IsGamepadKey() ? PlayerDevice::GetKeyName(Key, Row.HeldKey) : Key.GetDisplayName();
	}

	static void SetFill(const FPauseMenuRowView& View, float Share)
	{
		if (!View.Filled || !View.Rest)
		{
			return;
		}
		FSlateChildSize Size(ESlateSizeRule::Fill);
		Size.Value = FMath::Clamp(Share, 0.f, 1.f);
		View.Filled->SetSize(Size);
		Size.Value = 1.f - Size.Value;
		View.Rest->SetSize(Size);
	}
}

// ---- Layout ----

void UPauseMenuWidget::Start(UPauseMenuSubsystem* InMenu, FName RootPage)
{
	Menu = InMenu;
	Pages.Reset();
	OpenPage(RootPage);
}

UTextBlock* UPauseMenuWidget::MakeText(const FText& Text, int32 Size, const FLinearColor& Color) const
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(Text);
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), Size));
	Block->SetColorAndOpacity(FSlateColor(Color));
	return Block;
}

TSharedRef<SWidget> UPauseMenuWidget::RebuildWidget()
{
	using namespace PauseMenuWidgetPrivate;
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		// The shade covers the screen and gets every mouse event; nothing above it does.
		UBorder* Shade = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Shade"));
		Shade->SetBrushColor(ShadeColor);
		Shade->SetPadding(FMargin(0.f));
		Shade->SetHorizontalAlignment(HAlign_Left);
		Shade->SetVerticalAlignment(VAlign_Fill);
		Shade->SetVisibility(ESlateVisibility::Visible);
		WidgetTree->RootWidget = Shade;

		USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Width->SetWidthOverride(PanelWidth);
		Width->SetVisibility(ESlateVisibility::HitTestInvisible);
		Shade->SetContent(Width);

		UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
		Panel->SetBrushColor(PanelColor);
		Panel->SetPadding(FMargin(90.f, 90.f, 60.f, 44.f));
		Width->SetContent(Panel);

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Panel->SetContent(Column);
		const auto AddToColumn = [Column](UWidget* Child, const FMargin& Space, bool bFill)
		{
			if (UVerticalBoxSlot* ChildSlot = Column->AddChildToVerticalBox(Child))
			{
				ChildSlot->SetPadding(Space);
				ChildSlot->SetHorizontalAlignment(HAlign_Fill);
				if (bFill)
				{
					ChildSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				}
			}
		};

		TitleText = MakeText(FText::GetEmpty(), 34, TextColor);
		AddToColumn(TitleText, FMargin(16.f, 0.f, 0.f, 8.f), false);
		BodyText = MakeText(FText::GetEmpty(), 14, DimColor);
		BodyText->SetAutoWrapText(true);
		AddToColumn(BodyText, FMargin(16.f, 0.f, 0.f, 28.f), false);
		List = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("List"));
		AddToColumn(List, FMargin(0.f), true);
		HelpText = MakeText(FText::GetEmpty(), 14, NoticeColor);
		HelpText->SetAutoWrapText(true);
		AddToColumn(HelpText, FMargin(16.f, 18.f, 0.f, 18.f), false);
		HintText = MakeText(FText::GetEmpty(), 12, DimColor);
		AddToColumn(HintText, FMargin(16.f, 0.f, 0.f, 0.f), false);

		Refresh(true);
	}
	return Super::RebuildWidget();
}

void UPauseMenuWidget::BuildRows()
{
	using namespace PauseMenuWidgetPrivate;
	Views.Reset();
	List->ClearChildren();
	for (const FPauseMenuRow& Row : Content.Rows)
	{
		FPauseMenuRowView& View = Views.AddDefaulted_GetRef();
		const bool bHeading = Row.Kind == EPauseMenuRow::Heading;
		View.Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		View.Plate->SetPadding(bHeading ? FMargin(16.f, 22.f, 16.f, 6.f) : FMargin(16.f, 9.f));

		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		View.Plate->SetContent(Line);
		View.Label = MakeText(Row.Label, bHeading ? 13 : 18, bHeading ? DimColor : TextColor);
		if (UHorizontalBoxSlot* LabelSlot = Line->AddChildToHorizontalBox(View.Label))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}

		if (Row.Kind == EPauseMenuRow::Slider)
		{
			USizeBox* Track = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Track->SetWidthOverride(TrackWidth);
			Track->SetHeightOverride(4.f);
			UHorizontalBox* Bar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			Track->SetContent(Bar);
			// An image without a texture is a plain rectangle.
			UImage* Fill = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Fill->SetColorAndOpacity(TextColor);
			UImage* Empty = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Empty->SetColorAndOpacity(OffColor);
			View.Filled = Bar->AddChildToHorizontalBox(Fill);
			View.Rest = Bar->AddChildToHorizontalBox(Empty);
			for (UHorizontalBoxSlot* Part : { View.Filled.Get(), View.Rest.Get() })
			{
				if (Part)
				{
					Part->SetHorizontalAlignment(HAlign_Fill);
					Part->SetVerticalAlignment(VAlign_Fill);
				}
			}
			View.Track = Track;
			if (UHorizontalBoxSlot* TrackSlot = Line->AddChildToHorizontalBox(Track))
			{
				TrackSlot->SetVerticalAlignment(VAlign_Center);
				TrackSlot->SetPadding(FMargin(16.f, 0.f, 16.f, 0.f));
			}
		}
		if (!bHeading && Row.Kind != EPauseMenuRow::Action)
		{
			View.Value = MakeText(FText::GetEmpty(), 16, TextColor);
			View.Value->SetJustification(ETextJustify::Right);
			View.Value->SetMinDesiredWidth(Row.Kind == EPauseMenuRow::Slider ? 70.f : 200.f);
			if (UHorizontalBoxSlot* ValueSlot = Line->AddChildToHorizontalBox(View.Value))
			{
				ValueSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		if (UScrollBoxSlot* PlateSlot = Cast<UScrollBoxSlot>(List->AddChild(View.Plate)))
		{
			PlateSlot->SetHorizontalAlignment(HAlign_Fill);
			PlateSlot->SetPadding(FMargin(0.f, 1.f));
		}
	}
}

FText UPauseMenuWidget::GetValueText(const FPauseMenuRow& Row, bool bListening) const
{
	using namespace PauseMenuWidgetPrivate;
	switch (Row.Kind)
	{
	case EPauseMenuRow::Toggle:
		return Row.Get() > 0.5f
			? GameText::Get(TEXT("PauseMenu.On"), LOCTEXT("On", "On"))
			: GameText::Get(TEXT("PauseMenu.Off"), LOCTEXT("Off", "Off"));
	case EPauseMenuRow::Slider:
		return Row.Format ? Row.Format(Row.Get()) : FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Row.Get() * 100.f)));
	case EPauseMenuRow::Choice:
	{
		const int32 Index = FMath::RoundToInt(Row.Get());
		return Row.Choices.IsValidIndex(Index) ? Row.Choices[Index] : GameText::Get(TEXT("PauseMenu.Custom"), LOCTEXT("Custom", "Custom"));
	}
	case EPauseMenuRow::Key:
		return bListening ? GameText::Get(TEXT("PauseMenu.PressKey"), LOCTEXT("PressKey", "Press a key...")) : GetKeyName(Row);
	default:
		return FText::GetEmpty();
	}
}

void UPauseMenuWidget::UpdateRows()
{
	using namespace PauseMenuWidgetPrivate;
	if (!List || Pages.Num() == 0)
	{
		return;
	}
	const int32 Selected = Pages.Last().Selected;
	for (int32 Index = 0; Index < Views.Num() && Index < Content.Rows.Num(); ++Index)
	{
		const FPauseMenuRow& Row = Content.Rows[Index];
		const FPauseMenuRowView& View = Views[Index];
		const bool bSelected = Index == Selected;
		const bool bHeading = Row.Kind == EPauseMenuRow::Heading;
		const FLinearColor Color = bHeading ? DimColor : (Row.bEnabled ? TextColor : OffColor);
		View.Plate->SetBrushColor(bSelected ? SelectedColor : FLinearColor::Transparent);
		View.Label->SetText(Row.Label);
		View.Label->SetColorAndOpacity(FSlateColor(Color));
		if (View.Value)
		{
			const bool bListening = bSelected && bListeningForKey;
			View.Value->SetText(GetValueText(Row, bListening));
			View.Value->SetColorAndOpacity(FSlateColor(bListening ? NoticeColor : Color));
		}
		if (Row.Kind == EPauseMenuRow::Slider)
		{
			SetFill(View, (Row.Get() - Row.Min) / FMath::Max(Row.Max - Row.Min, KINDA_SMALL_NUMBER));
		}
	}

	TitleText->SetText(Content.Title);
	FText Body = Content.Text;
	if (GetPage() == PauseMenuPage::KeepVideo)
	{
		Body = FText::Format(GameText::Get(TEXT("PauseMenu.KeepVideo.Countdown"), LOCTEXT("Countdown", "The old display comes back in {0} s.")),
			FText::AsNumber(FMath::CeilToInt(FMath::Max(0.f, VideoSecondsLeft))));
	}
	BodyText->SetText(Body);
	const FText Notice = Menu.IsValid() ? Menu->GetNotice() : FText::GetEmpty();
	const FText Help = Content.Rows.IsValidIndex(Selected) ? Content.Rows[Selected].Help : FText::GetEmpty();
	HelpText->SetText(Notice.IsEmpty() ? Help : Notice);
	HelpText->SetColorAndOpacity(FSlateColor(Notice.IsEmpty() ? DimColor : NoticeColor));
	if (PlayerDevice::IsUsingGamepad())
	{
		HintText->SetText(bListeningForKey
			? FText::Format(GameText::Get(TEXT("PauseMenu.Hint.Pad.Listening"), LOCTEXT("HintPadListening", "{0}: keep the current button")),
				PlayerDevice::GetKeyName(EKeys::Gamepad_Special_Right))
			: FText::Format(GameText::Get(TEXT("PauseMenu.Hint.Pad"), LOCTEXT("HintPad", "{0}: choose    Left, right: change    {1}: back")),
				PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Bottom), PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Right)));
	}
	else
	{
		HintText->SetText(bListeningForKey
			? GameText::Get(TEXT("PauseMenu.Hint.Listening"), LOCTEXT("HintListening", "Escape: keep the current key"))
			: GameText::Get(TEXT("PauseMenu.Hint"), LOCTEXT("Hint", "Enter: choose    Left, right: change    Escape: back")));
	}
}

void UPauseMenuWidget::Refresh(bool bForceRebuild)
{
	if (!Menu.IsValid() || Pages.Num() == 0)
	{
		return;
	}
	FPauseMenuPageContent New;
	Menu->BuildPage(GetPage(), New);
	bool bSame = !bForceRebuild && New.Rows.Num() == Content.Rows.Num() && Views.Num() == New.Rows.Num();
	for (int32 Index = 0; bSame && Index < New.Rows.Num(); ++Index)
	{
		bSame = New.Rows[Index].Id == Content.Rows[Index].Id && New.Rows[Index].Kind == Content.Rows[Index].Kind;
	}
	Content = MoveTemp(New);
	if (!List)
	{
		return; // not built yet
	}
	if (!bSame)
	{
		BuildRows();
	}
	if (!CanSelect(Pages.Last().Selected))
	{
		Pages.Last().Selected = INDEX_NONE;
		MoveSelection(1);
	}
	UpdateRows();
}

// ---- Pages ----

void UPauseMenuWidget::OpenPage(FName Page)
{
	if (Menu.IsValid() && Pages.Num() > 0)
	{
		Menu->NotifyPageLeft(GetPage(), Page);
	}
	bListeningForKey = false;
	bDragging = false;
	if (Page == PauseMenuPage::KeepVideo)
	{
		bVideoSettled = false;
		VideoSecondsLeft = GetDefault<UPauseMenuSettings>()->KeepVideoSeconds;
	}
	FOpenPage& Opened = Pages.AddDefaulted_GetRef();
	Opened.Id = Page;
	Refresh(true);
	if (Menu.IsValid())
	{
		Menu->NotifyPageShown(Page);
	}
}

void UPauseMenuWidget::GoBack()
{
	if (!Menu.IsValid())
	{
		return;
	}
	if (Pages.Num() <= 1)
	{
		Menu->Close();
		return;
	}
	const FName Next = Pages.Last(1).Id;
	Menu->NotifyPageLeft(GetPage(), Next);
	bListeningForKey = false;
	bDragging = false;
	Pages.Pop();
	Refresh(true);
	Select(Pages.Last().Selected, true);
	Menu->NotifyPageShown(Next);
}

void UPauseMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (GetPage() == PauseMenuPage::KeepVideo && !bVideoSettled)
	{
		VideoSecondsLeft -= InDeltaTime;
		if (VideoSecondsLeft <= 0.f)
		{
			GoBack(); // leaving without an answer puts the old display back
		}
		else
		{
			UpdateRows();
		}
	}
}

// ---- Selection ----

bool UPauseMenuWidget::CanSelect(int32 Index) const
{
	// A row that cannot be used now can still be selected: its help says why.
	return Content.Rows.IsValidIndex(Index) && Content.Rows[Index].Kind != EPauseMenuRow::Heading;
}

FPauseMenuRow* UPauseMenuWidget::GetSelectedRow()
{
	const int32 Selected = Pages.Num() > 0 ? Pages.Last().Selected : INDEX_NONE;
	return Content.Rows.IsValidIndex(Selected) ? &Content.Rows[Selected] : nullptr;
}

void UPauseMenuWidget::Select(int32 Index, bool bScroll)
{
	if (!CanSelect(Index) || Pages.Num() == 0)
	{
		return;
	}
	if (Pages.Last().Selected != Index)
	{
		Pages.Last().Selected = Index;
		if (Menu.IsValid())
		{
			Menu->SetNotice(FText::GetEmpty());
		}
	}
	if (bScroll && List && Views.IsValidIndex(Index))
	{
		List->ScrollWidgetIntoView(Views[Index].Plate, /*AnimateScroll*/ false);
	}
	UpdateRows();
}

void UPauseMenuWidget::MoveSelection(int32 Direction)
{
	const int32 Count = Content.Rows.Num();
	if (Count == 0 || Pages.Num() == 0)
	{
		return;
	}
	int32 Index = Pages.Last().Selected;
	if (Index == INDEX_NONE && Direction < 0)
	{
		Index = 0;
	}
	for (int32 Tries = 0; Tries < Count; ++Tries)
	{
		Index = (Index + Direction + Count) % Count;
		if (CanSelect(Index))
		{
			Select(Index, true);
			return;
		}
	}
}

int32 UPauseMenuWidget::GetRowAt(const FVector2D& ScreenPosition) const
{
	// The rows scrolled out of the list keep a geometry.
	if (!List || !List->GetCachedGeometry().IsUnderLocation(ScreenPosition))
	{
		return INDEX_NONE;
	}
	for (int32 Index = 0; Index < Views.Num(); ++Index)
	{
		if (Views[Index].Plate && Views[Index].Plate->GetCachedGeometry().IsUnderLocation(ScreenPosition))
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

// ---- Values ----

void UPauseMenuWidget::Activate()
{
	const FPauseMenuRow* Selected = GetSelectedRow();
	if (!Selected || !Selected->bEnabled)
	{
		return;
	}
	const FPauseMenuRow Row = *Selected; // running it can replace the rows
	switch (Row.Kind)
	{
	case EPauseMenuRow::Action:
		if (Menu.IsValid())
		{
			Menu->SetNotice(FText::GetEmpty());
		}
		if (Row.Run)
		{
			Row.Run();
		}
		if (!Row.OpensPage.IsNone())
		{
			OpenPage(Row.OpensPage);
		}
		else if (Row.bGoesBack)
		{
			GoBack();
		}
		else
		{
			Refresh(false);
		}
		break;
	case EPauseMenuRow::Toggle:
		SetValue(Row.Get() > 0.5f ? 0.f : 1.f);
		break;
	case EPauseMenuRow::Choice:
		if (Row.Choices.Num() > 0)
		{
			SetValue(static_cast<float>((FMath::RoundToInt(Row.Get()) + 1) % Row.Choices.Num()));
		}
		break;
	case EPauseMenuRow::Key:
		ListenForKey();
		break;
	default:
		break;
	}
}

void UPauseMenuWidget::Adjust(int32 Direction)
{
	const FPauseMenuRow* Row = GetSelectedRow();
	if (!Row || !Row->bEnabled || !Row->Get)
	{
		return;
	}
	const float Now = Row->Get();
	switch (Row->Kind)
	{
	case EPauseMenuRow::Toggle:
		SetValue(Direction > 0 ? 1.f : 0.f);
		break;
	case EPauseMenuRow::Slider:
		SetValue(Now + Direction * Row->Step);
		break;
	case EPauseMenuRow::Choice:
		SetValue(static_cast<float>(FMath::Clamp(FMath::RoundToInt(Now) + Direction, 0, FMath::Max(0, Row->Choices.Num() - 1))));
		break;
	default:
		break;
	}
}

void UPauseMenuWidget::SetValue(float Value)
{
	const FPauseMenuRow* Selected = GetSelectedRow();
	if (!Selected || !Selected->Set)
	{
		return;
	}
	const TFunction<void(float)> Set = Selected->Set;
	if (Selected->Kind == EPauseMenuRow::Slider)
	{
		// On the steps, so that a value left with the mouse can be found again with the keys.
		const float Steps = FMath::RoundToFloat((Value - Selected->Min) / FMath::Max(Selected->Step, KINDA_SMALL_NUMBER));
		Value = FMath::Clamp(Selected->Min + Steps * Selected->Step, Selected->Min, Selected->Max);
	}
	Set(Value);
	Refresh(false);
}

void UPauseMenuWidget::SetSliderAt(const FVector2D& ScreenPosition)
{
	const int32 Selected = Pages.Num() > 0 ? Pages.Last().Selected : INDEX_NONE;
	const FPauseMenuRow* Row = GetSelectedRow();
	if (!Row || !Views.IsValidIndex(Selected) || !Views[Selected].Track)
	{
		return;
	}
	const FGeometry& Track = Views[Selected].Track->GetCachedGeometry();
	const FVector2D Local = FVector2D(Track.AbsoluteToLocal(ScreenPosition));
	const FVector2D Size = FVector2D(Track.GetLocalSize());
	if (Size.X > 1.0)
	{
		SetValue(FMath::Lerp(Row->Min, Row->Max, static_cast<float>(FMath::Clamp(Local.X / Size.X, 0.0, 1.0))));
	}
}

// ---- Keys to give ----

void UPauseMenuWidget::ListenForKey()
{
	bListeningForKey = true;
	if (Menu.IsValid())
	{
		Menu->SetNotice(FText::GetEmpty());
	}
	UpdateRows();
}

void UPauseMenuWidget::TakeKey(const FKey& Key)
{
	const FPauseMenuRow* Row = GetSelectedRow();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Right || !Row || !Row->SetKey)
	{
		bListeningForKey = false;
		UpdateRows();
		return;
	}
	if (!UPauseMenuKeys::IsAllowed(Key, Row->bGamepadKey))
	{
		return; // the other device: still listening
	}
	bListeningForKey = false;
	const TFunction<FText(const FKey&)> SetKey = Row->SetKey;
	const FText Told = SetKey(Key);
	if (Menu.IsValid())
	{
		Menu->SetNotice(Told);
	}
	Refresh(false);
}

// ---- Input ----

FReply UPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	using namespace PauseMenuWidgetPrivate;
	const FKey Key = InKeyEvent.GetKey();
	if (bListeningForKey)
	{
		if (!InKeyEvent.IsRepeat())
		{
			TakeKey(Key);
		}
		return FReply::Handled();
	}
	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		MoveSelection(-1);
	}
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		MoveSelection(1);
	}
	else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left)
	{
		Adjust(-1);
	}
	else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right)
	{
		Adjust(1);
	}
	else if (InKeyEvent.IsRepeat())
	{
		return FReply::Handled(); // the key that opened the menu, still held
	}
	else if (IsAcceptKey(Key))
	{
		Activate();
	}
	else if (IsBackKey(Key))
	{
		GoBack();
	}
	else if (Menu.IsValid())
	{
		// The key that opened the menu closes it, whatever the page.
		const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
		if (Settings->PauseKeys.Contains(Key) || (GIsEditor && Settings->EditorPauseKeys.Contains(Key)))
		{
			Menu->Close();
		}
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The keyboard stays here wherever the click lands.
	const FReply Reply = FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse);
	if (bListeningForKey)
	{
		TakeKey(InMouseEvent.GetEffectingButton());
		return Reply;
	}
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Reply;
	}
	const FVector2D Position = FVector2D(InMouseEvent.GetScreenSpacePosition());
	const int32 Index = GetRowAt(Position);
	if (!CanSelect(Index))
	{
		return Reply;
	}
	Select(Index, false);
	if (Content.Rows[Index].Kind != EPauseMenuRow::Slider)
	{
		Activate();
	}
	else if (Content.Rows[Index].bEnabled)
	{
		bDragging = true;
		SetSliderAt(Position);
	}
	return Reply;
}

FReply UPauseMenuWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bListeningForKey)
	{
		return FReply::Handled(); // a double click on the row must not give it the mouse button
	}
	// Two quick clicks are two clicks.
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPauseMenuWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	bDragging = false;
	return FReply::Handled();
}

FReply UPauseMenuWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D Position = FVector2D(InMouseEvent.GetScreenSpacePosition());
	if (bDragging && InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		SetSliderAt(Position);
		return FReply::Handled();
	}
	bDragging = false;
	const FVector2D Moved = FVector2D(InMouseEvent.GetCursorDelta());
	const int32 Index = GetRowAt(Position);
	// A still mouse must not take the selection back from the keyboard when the list scrolls under it.
	if (!bListeningForKey && !Moved.IsNearlyZero() && Pages.Num() > 0 && Index != Pages.Last().Selected && CanSelect(Index))
	{
		Select(Index, false);
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const float Delta = InMouseEvent.GetWheelDelta();
	if (bListeningForKey)
	{
		TakeKey(Delta > 0.f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
	}
	else if (List)
	{
		List->SetScrollOffset(FMath::Clamp(List->GetScrollOffset() - Delta * PauseMenuWidgetPrivate::WheelStep, 0.f, List->GetScrollOffsetOfEnd()));
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
