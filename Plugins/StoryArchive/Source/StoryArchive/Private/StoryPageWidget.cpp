#include "StoryPageWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "StoryArchiveSettings.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UStoryPageWidget::RebuildWidget()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return Super::RebuildWidget();
	}
	const UStoryArchiveSettings* Settings = GetDefault<UStoryArchiveSettings>();
	const FLinearColor Ink = Page.bNoticed ? FLinearColor(0.9f, 0.88f, 0.82f) : Settings->InkColor;
	const FLinearColor Sheet = Page.bNoticed ? FLinearColor(0.f, 0.f, 0.f, 0.72f) : Settings->PaperColor;

	UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	const auto AddText = [this, Lines, Settings](const FText& Text, int32 SizeOffset, const TCHAR* Style, const FLinearColor& Color, float SpaceAbove)
	{
		if (Text.IsEmpty())
		{
			return;
		}
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(FName(Style), FMath::Max(8, Settings->FontSize + SizeOffset)));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetAutoWrapText(true);
		Block->SetText(Text);
		if (UVerticalBoxSlot* LineSlot = Lines->AddChildToVerticalBox(Block))
		{
			LineSlot->SetPadding(FMargin(0.f, SpaceAbove, 0.f, 0.f));
		}
	};
	const FLinearColor Faded = Ink.CopyWithNewOpacity(0.65f);
	AddText(Page.Date, -3, TEXT("Regular"), Faded, 0.f);
	AddText(Page.Title, 5, TEXT("Bold"), Ink, 2.f);
	AddText(Page.Author, -2, TEXT("Italic"), Faded, 2.f);
	AddText(Page.Body, 0, TEXT("Regular"), Ink, 16.f);
	AddText(Page.Footer, -4, TEXT("Regular"), Faded, 18.f);

	// A fixed width keeps the wrapping stable.
	USizeBox* Limit = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Limit->SetWidthOverride(Page.bNoticed ? Settings->PageWidth * 0.75f : Settings->PageWidth);
	Limit->SetContent(Lines);
	UBorder* Paper = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Paper->SetBrushColor(Sheet);
	Paper->SetPadding(Page.bNoticed ? FMargin(24.f, 18.f) : FMargin(44.f, 36.f));
	Paper->SetContent(Limit);

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	if (UOverlaySlot* PaperSlot = Root->AddChildToOverlay(Paper))
	{
		PaperSlot->SetHorizontalAlignment(Page.bNoticed ? HAlign_Left : HAlign_Center);
		PaperSlot->SetVerticalAlignment(VAlign_Center);
		PaperSlot->SetPadding(Page.bNoticed ? FMargin(60.f, 0.f, 0.f, 0.f) : FMargin(0.f));
	}
	WidgetTree->RootWidget = Root;
	return Super::RebuildWidget();
}

void UStoryPageWidget::NativeConstruct()
{
	Super::NativeConstruct();
	OnPageShown();
}
