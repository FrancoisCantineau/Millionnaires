#include "TitleScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"
#include "Text/GameTextSettings.h"
#include "TitleScreenSubsystem.h"

#define LOCTEXT_NAMESPACE "TitleScreen"

namespace TitleScreenWidgetPrivate
{
	const FLinearColor Background(0.004f, 0.005f, 0.007f, 1.f);
	const FLinearColor TextColor(0.85f, 0.85f, 0.82f);
	const FLinearColor DimColor(0.45f, 0.46f, 0.47f);
	const FLinearColor WarningColor(0.95f, 0.7f, 0.35f);
	const FLinearColor ButtonColor(0.03f, 0.033f, 0.037f, 1.f);
	const FLinearColor SelectedColor(0.16f, 0.14f, 0.09f, 1.f);

	static UTextBlock* AddText(UWidgetTree* Tree, UVerticalBox* Column, const FText& Text, int32 Size, const FLinearColor& Color, const FMargin& Padding)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Text);
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		if (UVerticalBoxSlot* TextSlot = Column->AddChildToVerticalBox(Block))
		{
			TextSlot->SetPadding(Padding);
			TextSlot->SetHorizontalAlignment(HAlign_Left);
		}
		return Block;
	}
}

UTitleScreenSubsystem* UTitleScreenWidget::GetTitle() const
{
	return GetGameInstance() ? GetGameInstance()->GetSubsystem<UTitleScreenSubsystem>() : nullptr;
}

UWidget* UTitleScreenWidget::GetFirstFocus() const
{
	return Buttons.Num() > 0 ? Buttons[0].Get() : nullptr;
}

TSharedRef<SWidget> UTitleScreenWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		BuildScreen();
	}
	return Super::RebuildWidget();
}

void UTitleScreenWidget::BuildScreen()
{
	using namespace TitleScreenWidgetPrivate;

	UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Root->SetBrushColor(Background);
	Root->SetPadding(FMargin(140.f, 0.f, 0.f, 0.f));
	Root->SetHorizontalAlignment(HAlign_Left);
	Root->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Root;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Root->SetContent(Column);
	AddText(WidgetTree, Column, GameText::Get(TEXT("TitleScreen.Title"), LOCTEXT("Title", "Untitled game")), 52, TextColor, FMargin(0.f, 0.f, 0.f, 60.f));

	Buttons.Reset();
	FText Detail;
	const UTitleScreenSubsystem* Title = GetTitle();
	bHasSave = Title && Title->GetSave(Detail);
	TObjectPtr<UTextBlock> Label;
	if (bHasSave)
	{
		AddButton(Column, GameText::Get(TEXT("TitleScreen.Continue"), LOCTEXT("Continue", "Continue")), Label)
			->OnClicked.AddUniqueDynamic(this, &UTitleScreenWidget::HandleContinue);
		if (!Detail.IsEmpty())
		{
			AddText(WidgetTree, Column, Detail, 13, DimColor, FMargin(4.f, 0.f, 0.f, 18.f));
		}
	}
	AddButton(Column, GameText::Get(TEXT("TitleScreen.NewGame"), LOCTEXT("NewGame", "New game")), NewGameLabel)
		->OnClicked.AddUniqueDynamic(this, &UTitleScreenWidget::HandleNewGame);
	AddButton(Column, GameText::Get(TEXT("TitleScreen.Quit"), LOCTEXT("Quit", "Quit")), Label)
		->OnClicked.AddUniqueDynamic(this, &UTitleScreenWidget::HandleQuit);
	Message = AddText(WidgetTree, Column, FText::GetEmpty(), 15, WarningColor, FMargin(4.f, 24.f, 0.f, 0.f));
}

UButton* UTitleScreenWidget::AddButton(UVerticalBox* Column, const FText& Text, TObjectPtr<UTextBlock>& OutLabel)
{
	using namespace TitleScreenWidgetPrivate;

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(ButtonColor);
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), 24));
	Label->SetColorAndOpacity(FSlateColor(TextColor));
	Button->AddChild(Label);
	if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		ButtonSlot->SetHorizontalAlignment(HAlign_Left);
	}
	Buttons.Add(Button);
	OutLabel = Label;
	return Button;
}

void UTitleScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	for (UButton* Button : Buttons)
	{
		// Same look for the mouse, the keyboard and the gamepad.
		const bool bSelected = Button->IsHovered() || Button->HasKeyboardFocus();
		Button->SetBackgroundColor(bSelected ? TitleScreenWidgetPrivate::SelectedColor : TitleScreenWidgetPrivate::ButtonColor);
	}
}

void UTitleScreenWidget::HandleContinue()
{
	UTitleScreenSubsystem* Title = GetTitle();
	if (Title && !Title->Continue() && Message)
	{
		Message->SetText(GameText::Get(TEXT("TitleScreen.Error"), LOCTEXT("Error", "This game could not be opened.")));
	}
}

void UTitleScreenWidget::HandleNewGame()
{
	if (bHasSave && !bConfirming)
	{
		bConfirming = true;
		NewGameLabel->SetText(GameText::Get(TEXT("TitleScreen.NewGame.Confirm"), LOCTEXT("Confirm", "Start over")));
		Message->SetText(GameText::Get(TEXT("TitleScreen.NewGame.Warning"), LOCTEXT("Warning", "The saved game will be replaced. Press again to start over.")));
		return;
	}
	if (UTitleScreenSubsystem* Title = GetTitle())
	{
		Title->NewGame();
	}
}

void UTitleScreenWidget::HandleQuit()
{
	if (UTitleScreenSubsystem* Title = GetTitle())
	{
		Title->Quit();
	}
}

#undef LOCTEXT_NAMESPACE
