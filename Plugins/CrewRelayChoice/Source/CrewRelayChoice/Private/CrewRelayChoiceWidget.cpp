#include "CrewRelayChoiceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "CrewRelayChoiceSubsystem.h"
#include "CrewRelaySubsystem.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Input/PlayerDevice.h"
#include "Styling/CoreStyle.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "CrewRelayChoice"

namespace CrewRelayChoicePrivate
{
	static const FLinearColor RowColor(1.f, 1.f, 1.f, 0.f);
	static const FLinearColor SelectedColor(0.9f, 0.55f, 0.15f, 0.45f);
	constexpr float ColumnWidth = 900.f;
}

void UCrewRelayChoiceWidget::Start(UCrewRelayChoiceSubsystem* InOwner, const TArray<FCrewRelayCandidate>& InCandidates, float InSeconds)
{
	OwnerChoice = InOwner;
	Candidates = InCandidates;
	SecondsLeft = InSeconds;
}

UTextBlock* UCrewRelayChoiceWidget::MakeText(int32 Size, bool bBold, float Opacity) const
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")), Size));
	Block->SetColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.9f, 0.85f, Opacity)));
	return Block;
}

void UCrewRelayChoiceWidget::AddTo(UVerticalBox& Box, UWidget& Content, float SpaceAbove) const
{
	if (UVerticalBoxSlot* LineSlot = Box.AddChildToVerticalBox(&Content))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Fill);
		LineSlot->SetPadding(FMargin(0.f, SpaceAbove, 0.f, 0.f));
	}
}

TSharedRef<SWidget> UCrewRelayChoiceWidget::RebuildWidget()
{
	using namespace CrewRelayChoicePrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return Super::RebuildWidget();
	}

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* Title = MakeText(26, true, 1.f);
	Title->SetText(GameText::Get(TEXT("CrewRelayChoice.Title"), LOCTEXT("Title", "Who takes over?")));
	AddTo(*Column, *Title, 0.f);
	TimeLeft = MakeText(13, false, 0.6f);
	AddTo(*Column, *TimeLeft, 6.f);

	Rows.Reset();
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FCrewRelayCandidate& Candidate = Candidates[Index];
		UTextBlock* Name = MakeText(18, false, 1.f);
		Name->SetText(Candidate.Title.IsEmpty()
			? FText::Format(LOCTEXT("RowShort", "{0}. {1}"), FText::AsNumber(Index + 1), Candidate.DisplayName)
			: FText::Format(LOCTEXT("Row", "{0}. {1}, {2}"), FText::AsNumber(Index + 1), Candidate.DisplayName, Candidate.Title));
		UBorder* Row = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row->SetPadding(FMargin(12.f, 6.f));
		Row->SetContent(Name);
		AddTo(*Column, *Row, Index == 0 ? 24.f : 2.f);
		Rows.Add(Row);
	}

	Details = MakeText(15, false, 0.85f);
	Details->SetAutoWrapText(true);
	AddTo(*Column, *Details, 24.f);
	UTextBlock* Keys = MakeText(13, false, 0.6f);
	Keys->SetText(PlayerDevice::IsUsingGamepad()
		? FText::Format(GameText::Get(TEXT("CrewRelayChoice.KeysPad"), LOCTEXT("KeysPad", "Up / Down: look at someone     {0}: they go")),
			PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Bottom))
		: GameText::Get(TEXT("CrewRelayChoice.Keys"), LOCTEXT("Keys", "Up / Down: look at someone     Enter: they go")));
	AddTo(*Column, *Keys, 24.f);

	USizeBox* Limit = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Limit->SetWidthOverride(ColumnWidth);
	Limit->SetContent(Column);
	UOverlay* Center = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	if (UOverlaySlot* CenterSlot = Center->AddChildToOverlay(Limit))
	{
		CenterSlot->SetHorizontalAlignment(HAlign_Center);
		CenterSlot->SetVerticalAlignment(VAlign_Center);
	}
	UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Root"));
	Root->SetBrushColor(FLinearColor::Black);
	Root->SetHorizontalAlignment(HAlign_Fill);
	Root->SetVerticalAlignment(VAlign_Fill);
	Root->SetContent(Center);
	WidgetTree->RootWidget = Root;
	Select(0);
	return Super::RebuildWidget();
}

void UCrewRelayChoiceWidget::Select(int32 Index)
{
	if (!Candidates.IsValidIndex(Index))
	{
		return;
	}
	Selected = Index;
	for (int32 Row = 0; Row < Rows.Num(); ++Row)
	{
		Rows[Row]->SetBrushColor(Row == Selected ? CrewRelayChoicePrivate::SelectedColor : CrewRelayChoicePrivate::RowColor);
	}
	if (Details)
	{
		Details->SetText(FText::Join(FText::FromString(TEXT("\n")), Candidates[Selected].Lines));
	}
}

void UCrewRelayChoiceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UCrewRelayChoiceSubsystem* Choice = OwnerChoice.Get();
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	if (Choice && (!Relay || !Relay->IsChoosingRelay()))
	{
		Choice->Close();
		return;
	}
	DeafSeconds -= InDeltaTime;
	SecondsLeft = FMath::Max(0.f, SecondsLeft - InDeltaTime);
	const int32 Seconds = FMath::CeilToInt(SecondsLeft);
	if (TimeLeft && Seconds != ShownSeconds)
	{
		ShownSeconds = Seconds;
		TimeLeft->SetText(FText::Format(GameText::Get(TEXT("CrewRelayChoice.Time"), LOCTEXT("Time", "The ship does not wait. Without an answer, the fittest goes in {0} s.")), FText::AsNumber(Seconds)));
	}
}

void UCrewRelayChoiceWidget::Confirm()
{
	UCrewRelayChoiceSubsystem* Choice = OwnerChoice.Get();
	if (Choice && DeafSeconds <= 0.f && Candidates.IsValidIndex(Selected))
	{
		Choice->Choose(Candidates[Selected].CrewId);
	}
}

FReply UCrewRelayChoiceWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const int32 Count = FMath::Max(1, Candidates.Num());
	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		Select((Selected + Count - 1) % Count);
	}
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		Select((Selected + 1) % Count);
	}
	else if (!InKeyEvent.IsRepeat() && (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom))
	{
		Confirm();
	}
	return FReply::Handled();
}

int32 UCrewRelayChoiceWidget::GetRowAt(const FVector2D& ScreenPosition) const
{
	return Rows.IndexOfByPredicate([&ScreenPosition](const TObjectPtr<UBorder>& Row) { return Row && Row->GetCachedGeometry().IsUnderLocation(ScreenPosition); });
}

FReply UCrewRelayChoiceWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D Moved = FVector2D(InMouseEvent.GetCursorDelta());
	const int32 Row = GetRowAt(FVector2D(InMouseEvent.GetScreenSpacePosition()));
	if (!Moved.IsNearlyZero() && Row != INDEX_NONE && Row != Selected)
	{
		Select(Row);
	}
	return FReply::Handled();
}

FReply UCrewRelayChoiceWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FReply Reply = FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse);
	const int32 Row = GetRowAt(FVector2D(InMouseEvent.GetScreenSpacePosition()));
	if (Row != INDEX_NONE && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		Select(Row);
		Confirm();
	}
	return Reply;
}

#undef LOCTEXT_NAMESPACE
