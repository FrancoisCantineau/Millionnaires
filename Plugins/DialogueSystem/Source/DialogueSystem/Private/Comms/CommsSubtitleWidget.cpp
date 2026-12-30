#include "Comms/CommsSubtitleWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Comms/CommsSubtitleSettings.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UCommsSubtitleWidget::RebuildWidget()
{
	// A Widget Blueprint with its own layout keeps it; the bare C++ class builds one.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		const UCommsSubtitleSettings* Settings = GetDefault<UCommsSubtitleSettings>();
		UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Root"));
		Root->SetBrushColor(FLinearColor::Transparent);
		Root->SetPadding(FMargin(Settings->SideMargin, 0.f, Settings->SideMargin, Settings->BottomMargin));
		Root->SetHorizontalAlignment(HAlign_Fill);
		Root->SetVerticalAlignment(VAlign_Bottom);
		LineBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));
		Root->SetContent(LineBox);
		WidgetTree->RootWidget = Root;
	}
	return Super::RebuildWidget();
}

void UCommsSubtitleWidget::SetLines_Implementation(const TArray<FCommsSubtitleLine>& Lines)
{
	if (!LineBox || !WidgetTree)
	{
		return;
	}
	const UCommsSubtitlePreferences* Preferences = GetDefault<UCommsSubtitlePreferences>();
	const int32 FontSize = FMath::RoundToInt(GetDefault<UCommsSubtitleSettings>()->FontSize * FMath::Clamp(Preferences->Scale, 0.5f, 3.f));
	const float Background = FMath::Clamp(Preferences->BackgroundOpacity, 0.f, 1.f);
	auto AddText = [this, Background](const FText& Text, const FLinearColor& Color, const TCHAR* Typeface, int32 Size, float SpaceBelow)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Text);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(FName(Typeface), Size));
		Block->SetJustification(ETextJustify::Center);
		Block->SetAutoWrapText(true);
		Block->SetShadowOffset(FVector2D(1.5, 1.5));
		Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
		UWidget* Shown = Block;
		if (Background > 0.f)
		{
			UBorder* Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Plate->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, Background));
			Plate->SetPadding(FMargin(14.f, 3.f, 14.f, 3.f));
			Plate->SetContent(Block);
			Shown = Plate;
			SpaceBelow = 0.f; // the plates of one line touch
		}
		if (UVerticalBoxSlot* BoxSlot = LineBox->AddChildToVerticalBox(Shown))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, SpaceBelow));
		}
	};

	LineBox->ClearChildren();
	for (const FCommsSubtitleLine& Line : Lines)
	{
		if (!Line.Speaker.IsEmpty())
		{
			AddText(Line.Speaker, Line.SpeakerColor, TEXT("Bold"), FMath::Max(8, FontSize - 5), 2.f);
		}
		AddText(Line.Text, FLinearColor(0.95f, 0.95f, 0.92f), TEXT("Regular"), FontSize, 10.f);
	}
}
