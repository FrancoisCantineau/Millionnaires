#include "EndingWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "EndingScreenSubsystem.h"
#include "EndingsSettings.h"
#include "Input/PlayerDevice.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Endings"

namespace EndingWidgetPrivate
{
	static const FLinearColor TextColor(0.85f, 0.85f, 0.82f);
	static const FLinearColor DimColor(0.45f, 0.46f, 0.47f);
	static const FLinearColor ButtonColor(0.03f, 0.033f, 0.037f, 1.f);
	static const FLinearColor SelectedColor(0.16f, 0.14f, 0.09f, 1.f);

	static bool IsNextKey(const FKey& Key)
	{
		return Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom;
	}
}

void UEndingWidget::Start(const FEndingShow& InShow, bool bInOfferNewGame)
{
	Content = InShow;
	bOfferNewGame = bInOfferNewGame;
	PageIndex = 0;
}

TSharedRef<SWidget> UEndingWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildScreen();
	}
	return Super::RebuildWidget();
}

void UEndingWidget::BuildScreen()
{
	UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Root->SetBrushColor(FLinearColor::Black);
	Root->SetHorizontalAlignment(HAlign_Center);
	Root->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Root;

	// A fixed width keeps the wrapping stable.
	USizeBox* Limit = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Limit->SetWidthOverride(GetDefault<UEndingsSettings>()->TextWidth);
	Root->SetContent(Limit);
	Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Limit->SetContent(Column);
	ShowPage();
}

UTextBlock* UEndingWidget::AddText(int32 SizeOffset, const FLinearColor& Color, float SpaceAbove)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), FMath::Max(8, GetDefault<UEndingsSettings>()->FontSize + SizeOffset)));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetAutoWrapText(true);
	if (UVerticalBoxSlot* TextSlot = Column->AddChildToVerticalBox(Block))
	{
		TextSlot->SetPadding(FMargin(0.f, SpaceAbove, 0.f, 0.f));
	}
	return Block;
}

UButton* UEndingWidget::AddButton(const FText& Text, TObjectPtr<UTextBlock>& OutLabel)
{
	using namespace EndingWidgetPrivate;
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(ButtonColor);
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), GetDefault<UEndingsSettings>()->FontSize));
	Label->SetColorAndOpacity(FSlateColor(TextColor));
	Button->AddChild(Label);
	if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		ButtonSlot->SetHorizontalAlignment(HAlign_Left);
	}
	// Not before MinPageSeconds: the key that turned the last page must not press it.
	Button->SetIsEnabled(false);
	Buttons.Add(Button);
	OutLabel = Label;
	return Button;
}

void UEndingWidget::ShowPage()
{
	using namespace EndingWidgetPrivate;
	PageSeconds = 0.f;
	Buttons.Reset();
	Column->ClearChildren();
	Column->SetRenderOpacity(0.f);
	if (!IsLastPage())
	{
		Paragraph = AddText(0, TextColor, 0.f);
		Paragraph->SetText(Content.Pages[PageIndex]);
		Note = AddText(-8, DimColor, 48.f);
		Note->SetText(PlayerDevice::IsUsingGamepad()
			? FText::Format(GameText::Get(TEXT("Ending.Next.Pad"), LOCTEXT("NextPad", "{0} to go on")), PlayerDevice::GetKeyName(EKeys::Gamepad_FaceButton_Bottom))
			: GameText::Get(TEXT("Ending.Next"), LOCTEXT("Next", "Enter, or click, to go on")));
		return;
	}
	Paragraph = AddText(22, TextColor, 0.f);
	Paragraph->SetText(Content.Title);
	Note = AddText(-4, DimColor, 14.f);
	Note->SetText(Content.GoingOn);
	AddText(0, DimColor, 14.f); // an empty line above the buttons
	TObjectPtr<UTextBlock> Label;
	AddButton(GameText::Get(TEXT("Ending.GoOn"), LOCTEXT("GoOn", "Go on playing")), Label)
		->OnClicked.AddUniqueDynamic(this, &UEndingWidget::HandleGoOn);
	if (bOfferNewGame)
	{
		AddButton(GameText::Get(TEXT("Ending.NewGame"), LOCTEXT("NewGame", "New game")), NewGameLabel)
			->OnClicked.AddUniqueDynamic(this, &UEndingWidget::HandleNewGame);
	}
}

void UEndingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Column)
	{
		return; // a Widget Blueprint that draws its own
	}
	const UEndingsSettings* Settings = GetDefault<UEndingsSettings>();
	const bool bWasReady = PageSeconds >= Settings->MinPageSeconds;
	PageSeconds += InDeltaTime;
	Column->SetRenderOpacity(Settings->FadeSeconds > 0.f ? FMath::Clamp(PageSeconds / Settings->FadeSeconds, 0.f, 1.f) : 1.f);
	if (!bWasReady && PageSeconds >= Settings->MinPageSeconds && Buttons.Num() > 0)
	{
		for (UButton* Button : Buttons)
		{
			Button->SetIsEnabled(true);
		}
		Buttons[0]->SetKeyboardFocus();
	}
	for (UButton* Button : Buttons)
	{
		// Same look for the mouse, the keyboard and the gamepad.
		const bool bSelected = Button->IsHovered() || Button->HasKeyboardFocus();
		Button->SetBackgroundColor(bSelected ? EndingWidgetPrivate::SelectedColor : EndingWidgetPrivate::ButtonColor);
	}
}

void UEndingWidget::Next()
{
	if (!IsLastPage() && PageSeconds >= GetDefault<UEndingsSettings>()->MinPageSeconds)
	{
		++PageIndex;
		ShowPage();
	}
}

FReply UEndingWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (Column && !IsLastPage() && EndingWidgetPrivate::IsNextKey(InKeyEvent.GetKey()))
	{
		if (!InKeyEvent.IsRepeat())
		{
			Next();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UEndingWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Column && !IsLastPage())
	{
		Next();
	}
	else if (Buttons.Num() > 0)
	{
		Buttons[0]->SetKeyboardFocus(); // a click beside the buttons must not lose the keyboard
	}
	return FReply::Handled();
}

void UEndingWidget::HandleGoOn()
{
	if (UEndingScreenSubsystem* Screen = UEndingScreenSubsystem::Get(this))
	{
		Screen->GoOn();
	}
}

void UEndingWidget::HandleNewGame()
{
	if (!bConfirming)
	{
		bConfirming = true;
		NewGameLabel->SetText(GameText::Get(TEXT("Ending.NewGame.Confirm"), LOCTEXT("NewGameConfirm", "Start over")));
		Note->SetText(GameText::Get(TEXT("Ending.NewGame.Warning"), LOCTEXT("NewGameWarning", "The saved game will be replaced. Press again to start over.")));
		return;
	}
	UEndingScreenSubsystem* Screen = UEndingScreenSubsystem::Get(this);
	if (!Screen || !Screen->NewGame())
	{
		Note->SetText(GameText::Get(TEXT("Ending.NewGame.Error"), LOCTEXT("NewGameError", "A new game could not be started.")));
	}
}

#undef LOCTEXT_NAMESPACE
