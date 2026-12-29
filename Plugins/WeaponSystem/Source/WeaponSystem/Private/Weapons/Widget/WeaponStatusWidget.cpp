#include "Weapons/Widget/WeaponStatusWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UWeaponStatusWidget::RebuildWidget()
{
	// A Widget Blueprint with its own layout keeps it; the bare C++ class builds one.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Root"));
		Root->SetBrushColor(FLinearColor::Transparent);
		Root->SetPadding(FMargin(60.f, 0.f, 60.f, 48.f));
		Root->SetHorizontalAlignment(HAlign_Right);
		Root->SetVerticalAlignment(VAlign_Bottom);
		StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StatusText"));
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.88f, 0.82f)));
		StatusText->SetFont(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), 15));
		StatusText->SetShadowOffset(FVector2D(1.0, 1.0));
		StatusText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
		Root->SetContent(StatusText);
		WidgetTree->RootWidget = Root;
	}
	return Super::RebuildWidget();
}

void UWeaponStatusWidget::ShowStatus_Implementation(const FText& Text)
{
	if (StatusText)
	{
		StatusText->SetText(Text);
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UWeaponStatusWidget::HideStatus_Implementation()
{
	SetVisibility(ESlateVisibility::Collapsed);
}
