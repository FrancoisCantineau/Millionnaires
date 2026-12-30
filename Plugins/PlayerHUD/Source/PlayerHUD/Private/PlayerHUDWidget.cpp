#include "PlayerHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "PlayerHUDSettings.h"
#include "PlayerHUDSubsystem.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUD"

// ---- Building blocks ----

float UPlayerHUDWidget::Scaled(float Units) const
{
	return Units * FMath::Clamp(GetDefault<UPlayerHUDPreferences>()->Scale, 0.7f, 2.f);
}

FLinearColor UPlayerHUDWidget::GetAlertColor(EHUDAlert Alert)
{
	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	switch (Alert)
	{
	case EHUDAlert::Low:
		return Settings->LowColor;
	case EHUDAlert::Critical:
		return Settings->CriticalColor;
	default:
		return Settings->TextColor;
	}
}

FText UPlayerHUDWidget::MarkAlert(const FText& Text, EHUDAlert Alert)
{
	if (Alert != EHUDAlert::Low && Alert != EHUDAlert::Critical)
	{
		return Text;
	}
	if (!GetDefault<UPlayerHUDPreferences>()->bAlertMarks)
	{
		return Text;
	}
	const FString Mark = Alert == EHUDAlert::Critical ? TEXT("!!") : TEXT("!");
	return FText::FromString(Text.IsEmpty() ? Mark : Mark + TEXT(" ") + Text.ToString());
}

void UPlayerHUDWidget::SetTextIfNew(UTextBlock* Block, const FText& Text)
{
	if (Block && !Block->GetText().EqualTo(Text))
	{
		Block->SetText(Text);
	}
}

void UPlayerHUDWidget::SetWidgetOpacity(UWidget* Target, float Opacity)
{
	if (!Target)
	{
		return;
	}
	const bool bShown = Opacity > 0.005f;
	const ESlateVisibility Wanted = bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (Target->GetVisibility() != Wanted)
	{
		Target->SetVisibility(Wanted);
	}
	if (bShown && !FMath::IsNearlyEqual(Target->GetRenderOpacity(), Opacity, 0.002f))
	{
		Target->SetRenderOpacity(Opacity);
	}
}

UTextBlock* UPlayerHUDWidget::MakeText(int32 Size, bool bBold, const FLinearColor& Color) const
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")), FMath::RoundToInt(Scaled(static_cast<float>(Size)))));
	Block->SetColorAndOpacity(FSlateColor(Color));
	// Readable over a white wall as over the dark.
	Block->SetShadowOffset(FVector2D(1.0, 1.0));
	Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f));
	return Block;
}

UBorder* UPlayerHUDWidget::MakePlate(UWidget* Content) const
{
	const bool bBackground = GetDefault<UPlayerHUDPreferences>()->bTextBackground;
	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Plate->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, bBackground ? 0.6f : 0.f));
	Plate->SetPadding(bBackground ? FMargin(Scaled(10.f), Scaled(6.f)) : FMargin(0.f));
	Plate->SetContent(Content);
	return Plate;
}

FPlayerHUDBar UPlayerHUDWidget::MakeBar(float Width) const
{
	FPlayerHUDBar Bar;
	Bar.Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Bar.Box->SetWidthOverride(Scaled(Width));
	Bar.Box->SetHeightOverride(FMath::Max(2.f, Scaled(GetDefault<UPlayerHUDSettings>()->BarHeight)));

	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	// An image without a texture is a plain rectangle.
	Bar.Fill = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	UImage* Rest = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Rest->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	Bar.FillSlot = Line->AddChildToHorizontalBox(Bar.Fill);
	Bar.RestSlot = Line->AddChildToHorizontalBox(Rest);
	for (UHorizontalBoxSlot* Part : { Bar.FillSlot.Get(), Bar.RestSlot.Get() })
	{
		if (Part)
		{
			Part->SetHorizontalAlignment(HAlign_Fill);
			Part->SetVerticalAlignment(VAlign_Fill);
		}
	}
	Bar.Box->SetContent(Line);
	return Bar;
}

void UPlayerHUDWidget::SetBar(const FPlayerHUDBar& Bar, float Ratio, const FLinearColor& Color) const
{
	if (!Bar.Fill || !Bar.FillSlot || !Bar.RestSlot)
	{
		return;
	}
	const float Share = FMath::Clamp(Ratio, 0.f, 1.f);
	FSlateChildSize Size(ESlateSizeRule::Fill);
	Size.Value = Share;
	Bar.FillSlot->SetSize(Size);
	Size.Value = 1.f - Share;
	Bar.RestSlot->SetSize(Size);
	Bar.Fill->SetColorAndOpacity(Color);
}

// ---- Layout ----

TSharedRef<SWidget> UPlayerHUDWidget::RebuildWidget()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return Super::RebuildWidget();
	}

	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	const int32 Font = Settings->FontSize;
	const FLinearColor Color = Settings->TextColor;
	const float Side = Settings->SideMargin;
	const float Edge = Settings->VerticalMargin;

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	const auto Place = [Root](UWidget* Content, EHorizontalAlignment Horizontal, EVerticalAlignment Vertical, const FMargin& Margin)
	{
		if (UOverlaySlot* RootSlot = Root->AddChildToOverlay(Content))
		{
			RootSlot->SetHorizontalAlignment(Horizontal);
			RootSlot->SetVerticalAlignment(Vertical);
			RootSlot->SetPadding(Margin);
		}
	};
	const auto AddLine = [](UVerticalBox* Box, UWidget* Content, EHorizontalAlignment Horizontal, float SpaceAbove)
	{
		if (UVerticalBoxSlot* LineSlot = Box->AddChildToVerticalBox(Content))
		{
			LineSlot->SetHorizontalAlignment(Horizontal);
			LineSlot->SetPadding(FMargin(0.f, SpaceAbove, 0.f, 0.f));
		}
	};

	// Body, bottom left.
	BodyColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(BodyColumn, HAlign_Left, VAlign_Bottom, FMargin(Side, 0.f, 0.f, Edge));

	// Hands, bottom right: the gauges above the weapon.
	UVerticalBox* Hands = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GearColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AddLine(Hands, GearColumn, HAlign_Right, 0.f);

	UVerticalBox* WeaponBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* Rounds = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	WeaponAmmo = MakeText(Font + 11, true, Color);
	WeaponReserve = MakeText(Font + 1, false, Color.CopyWithNewOpacity(0.7f));
	Rounds->AddChildToHorizontalBox(WeaponAmmo);
	if (UHorizontalBoxSlot* ReserveSlot = Rounds->AddChildToHorizontalBox(WeaponReserve))
	{
		ReserveSlot->SetVerticalAlignment(VAlign_Bottom);
		ReserveSlot->SetPadding(FMargin(Scaled(7.f), 0.f, 0.f, Scaled(4.f)));
	}
	WeaponName = MakeText(Font, false, Color);
	WeaponStatus = MakeText(Font - 1, true, Color);
	WeaponBar = MakeBar(Settings->BarWidth);
	AddLine(WeaponBox, Rounds, HAlign_Right, 0.f);
	AddLine(WeaponBox, WeaponName, HAlign_Right, 0.f);
	AddLine(WeaponBox, WeaponBar.Box, HAlign_Right, Scaled(5.f));
	AddLine(WeaponBox, WeaponStatus, HAlign_Right, Scaled(4.f));
	WeaponPlate = MakePlate(WeaponBox);
	AddLine(Hands, WeaponPlate, HAlign_Right, Scaled(12.f));
	Place(Hands, HAlign_Right, VAlign_Bottom, FMargin(0.f, 0.f, Side, Edge));

	// Mission, top left. Long texts wrap: a fixed width keeps the wrapping stable.
	const auto MakeList = [this](float Width, TObjectPtr<UVerticalBox>& OutBox)
	{
		OutBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		USizeBox* Limit = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Limit->SetWidthOverride(Scaled(Width));
		Limit->SetContent(OutBox);
		return MakePlate(Limit);
	};
	ObjectivePlate = MakeList(440.f, ObjectiveBox);
	Place(ObjectivePlate, HAlign_Left, VAlign_Top, FMargin(Side, Edge, 0.f, 0.f));

	// Radio, top right.
	RadioPlate = MakeList(400.f, RadioBox);
	Place(RadioPlate, HAlign_Right, VAlign_Top, FMargin(0.f, Edge, Side, 0.f));

	// Notices, top centre.
	NoticeBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(NoticeBox, HAlign_Center, VAlign_Top, FMargin(0.f, Edge + Scaled(70.f), 0.f, 0.f));

	// Prompt and work in progress, under the centre. Its own half of the screen: it grows downwards.
	UVerticalBox* Centre = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* PromptLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	PromptKey = MakeText(Font, true, FLinearColor(0.02f, 0.02f, 0.02f));
	PromptKey->SetShadowColorAndOpacity(FLinearColor::Transparent);
	PromptKeyPlate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	PromptKeyPlate->SetBrushColor(Color);
	PromptKeyPlate->SetPadding(FMargin(Scaled(7.f), Scaled(1.f)));
	PromptKeyPlate->SetContent(PromptKey);
	PromptText = MakeText(Font + 2, false, Color);
	if (UHorizontalBoxSlot* KeySlot = PromptLine->AddChildToHorizontalBox(PromptKeyPlate))
	{
		KeySlot->SetVerticalAlignment(VAlign_Center);
		KeySlot->SetPadding(FMargin(0.f, 0.f, Scaled(9.f), 0.f));
	}
	PromptIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	PromptIcon->SetDesiredSizeOverride(FVector2D(Scaled(Font * 2.4f), Scaled(Font * 2.4f)));
	if (UHorizontalBoxSlot* IconSlot = PromptLine->AddChildToHorizontalBox(PromptIcon))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
		IconSlot->SetPadding(FMargin(0.f, 0.f, Scaled(9.f), 0.f));
	}
	if (UHorizontalBoxSlot* TextSlot = PromptLine->AddChildToHorizontalBox(PromptText))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	PromptPlate = MakePlate(PromptLine);
	AddLine(Centre, PromptPlate, HAlign_Center, 0.f);

	UVerticalBox* Work = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ProgressLabel = MakeText(Font - 1, false, Color);
	ProgressBar = MakeBar(Settings->BarWidth * 1.6f);
	AddLine(Work, ProgressLabel, HAlign_Center, 0.f);
	AddLine(Work, ProgressBar.Box, HAlign_Center, Scaled(5.f));
	ProgressPlate = MakePlate(Work);
	AddLine(Centre, ProgressPlate, HAlign_Center, Scaled(12.f));

	// Two equal halves put the block just under the centre, whatever its height and the screen's.
	UVerticalBox* Halves = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UOverlay* Upper = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UOverlay* Lower = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	for (UOverlay* Half : { Upper, Lower })
	{
		if (UVerticalBoxSlot* HalfSlot = Halves->AddChildToVerticalBox(Half))
		{
			HalfSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			HalfSlot->SetHorizontalAlignment(HAlign_Fill);
			HalfSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
	if (UOverlaySlot* CentreSlot = Lower->AddChildToOverlay(Centre))
	{
		CentreSlot->SetHorizontalAlignment(HAlign_Center);
		CentreSlot->SetVerticalAlignment(VAlign_Top);
		CentreSlot->SetPadding(FMargin(0.f, Settings->PromptOffset, 0.f, 0.f));
	}
	Place(Halves, HAlign_Fill, VAlign_Fill, FMargin(0.f));

	// Nothing until the first refresh.
	for (UWidget* Hidden : TArray<UWidget*>{ WeaponPlate, ObjectivePlate, RadioPlate, PromptPlate, ProgressPlate })
	{
		Hidden->SetVisibility(ESlateVisibility::Collapsed);
	}

	WidgetTree->RootWidget = Root;
	return Super::RebuildWidget();
}

// ---- Content ----

void UPlayerHUDWidget::RefreshContent_Implementation(UPlayerHUDSubsystem* HUD)
{
	if (!HUD || !BodyColumn || !GearColumn)
	{
		return; // a Widget Blueprint with its own layout
	}

	RefreshGauges(*HUD, EHUDSide::Body, BodyColumn);
	RefreshGauges(*HUD, EHUDSide::Gear, GearColumn);
	RefreshWeapon(HUD->GetWeapon());
	RefreshObjective(HUD->GetObjective());
	RefreshPrompt(HUD->GetPrompt(), HUD->GetProgress());
	RefreshRadio(HUD->GetRadioLog());
	RefreshNotices(HUD->GetNotices());
}

void UPlayerHUDWidget::RefreshGauges(const UPlayerHUDSubsystem& HUD, EHUDSide Side, UVerticalBox* Column)
{
	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	const TArray<FHUDGauge> Gauges = HUD.GetGauges(Side);

	// A new gauge: the column is laid out again, last of the order on top.
	const bool bNew = Gauges.ContainsByPredicate([this](const FHUDGauge& Gauge) { return !GaugeRows.Contains(Gauge.Id); });
	if (bNew)
	{
		// Rows of gauges that are gone leave the map with the column.
		for (auto It = GaugeRows.CreateIterator(); It; ++It)
		{
			if (!It.Value().Row || It.Value().Row->GetParent() == Column)
			{
				It.RemoveCurrent();
			}
		}
		Column->ClearChildren();
		for (int32 Index = Gauges.Num() - 1; Index >= 0; --Index)
		{
			FPlayerHUDGaugeRow Row;
			Row.Label = MakeText(Settings->FontSize - 1, false, Settings->TextColor);
			Row.Value = MakeText(Settings->FontSize - 1, true, Settings->TextColor);
			Row.Bar = MakeBar(Settings->BarWidth);

			UHorizontalBox* Texts = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UHorizontalBoxSlot* LabelSlot = Texts->AddChildToHorizontalBox(Row.Label))
			{
				LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}
			if (UHorizontalBoxSlot* ValueSlot = Texts->AddChildToHorizontalBox(Row.Value))
			{
				ValueSlot->SetPadding(FMargin(Scaled(10.f), 0.f, 0.f, 0.f));
			}
			UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			if (UVerticalBoxSlot* TextsSlot = Lines->AddChildToVerticalBox(Texts))
			{
				TextsSlot->SetHorizontalAlignment(HAlign_Fill);
			}
			if (UVerticalBoxSlot* BarSlot = Lines->AddChildToVerticalBox(Row.Bar.Box))
			{
				BarSlot->SetHorizontalAlignment(HAlign_Left);
				BarSlot->SetPadding(FMargin(0.f, Scaled(3.f), 0.f, 0.f));
			}
			Row.Row = MakePlate(Lines);
			Row.Row->SetVisibility(ESlateVisibility::Collapsed);
			if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Row.Row))
			{
				RowSlot->SetHorizontalAlignment(Side == EHUDSide::Body ? HAlign_Left : HAlign_Right);
				RowSlot->SetPadding(FMargin(0.f, Scaled(10.f), 0.f, 0.f));
			}
			GaugeRows.Add(Gauges[Index].Id, Row);
		}
	}

	for (const FHUDGauge& Gauge : Gauges)
	{
		const FPlayerHUDGaugeRow* Row = GaugeRows.Find(Gauge.Id);
		if (!Row || !Row->Row)
		{
			continue;
		}
		const FLinearColor Color = GetAlertColor(Gauge.Alert);
		SetTextIfNew(Row->Label, Gauge.Label);
		SetTextIfNew(Row->Value, MarkAlert(Gauge.Value, Gauge.Alert));
		Row->Value->SetColorAndOpacity(FSlateColor(Color));
		SetBar(Row->Bar, Gauge.Ratio, Color);
	}
}

void UPlayerHUDWidget::RefreshWeapon(const FHUDWeapon& Weapon)
{
	const auto ShowText = [](UTextBlock* Block, const FText& Text)
	{
		SetTextIfNew(Block, Text);
		Block->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	};
	const FLinearColor Color = GetAlertColor(Weapon.Alert);
	ShowText(WeaponName, Weapon.Name);
	ShowText(WeaponAmmo, Weapon.Ammo);
	ShowText(WeaponReserve, Weapon.Reserve);
	ShowText(WeaponStatus, MarkAlert(Weapon.Status, Weapon.Alert));
	WeaponStatus->SetColorAndOpacity(FSlateColor(Color));
	WeaponBar.Box->SetVisibility(Weapon.Condition >= 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	SetBar(WeaponBar, Weapon.Condition, Color);
}

void UPlayerHUDWidget::RefreshObjective(const FHUDObjective& Objective)
{
	FString Shown = Objective.Title.ToString() + TEXT("|") + Objective.Status.ToString() + FString::FromInt(static_cast<int32>(Objective.Alert));
	for (const FHUDObjectiveLine& Line : Objective.Lines)
	{
		Shown += (Line.bDone ? TEXT("|x") : TEXT("|-")) + Line.Text.ToString();
	}
	for (const FText& Detail : Objective.Details)
	{
		Shown += TEXT("|.") + Detail.ToString();
	}
	if (Shown == ObjectiveShown)
	{
		return;
	}
	ObjectiveShown = Shown;

	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	const int32 Font = Settings->FontSize;
	const auto AddText = [this](const FText& Text, int32 Size, bool bBold, const FLinearColor& Color, float SpaceAbove)
	{
		if (Text.IsEmpty())
		{
			return;
		}
		UTextBlock* Block = MakeText(Size, bBold, Color);
		Block->SetAutoWrapText(true);
		Block->SetText(Text);
		if (UVerticalBoxSlot* LineSlot = ObjectiveBox->AddChildToVerticalBox(Block))
		{
			LineSlot->SetPadding(FMargin(0.f, Scaled(SpaceAbove), 0.f, 0.f));
		}
	};
	ObjectiveBox->ClearChildren();
	AddText(Objective.Title, Font + 2, true, Settings->TextColor, 0.f);
	AddText(Objective.Status.IsEmpty() ? Objective.Status : MarkAlert(Objective.Status, Objective.Alert), Font - 1, true, GetAlertColor(Objective.Alert), 2.f);
	for (const FHUDObjectiveLine& Line : Objective.Lines)
	{
		// Said in words too, not only by a dimmer colour.
		const FText Text = Line.bDone ? FText::Format(GameText::Get(TEXT("HUD.Objective.Done"), LOCTEXT("ObjectiveDone", "{0} (done)")), Line.Text) : Line.Text;
		AddText(Text, Font, false, Settings->TextColor.CopyWithNewOpacity(Line.bDone ? 0.45f : 1.f), 5.f);
	}
	for (const FText& Detail : Objective.Details)
	{
		AddText(Detail, Font - 1, false, Settings->TextColor.CopyWithNewOpacity(0.7f), 4.f);
	}
}

void UPlayerHUDWidget::RefreshPrompt(const FHUDPrompt& Prompt, const TArray<FHUDProgress>& Progress)
{
	SetTextIfNew(PromptText, Prompt.Text);
	SetTextIfNew(PromptKey, Prompt.Key);
	const bool bIcon = Prompt.KeyIcon != nullptr;
	if (bIcon && PromptIcon->GetBrush().GetResourceObject() != Prompt.KeyIcon)
	{
		PromptIcon->SetBrushFromTexture(Prompt.KeyIcon);
	}
	PromptIcon->SetVisibility(bIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	PromptKeyPlate->SetVisibility(bIcon || Prompt.Key.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (Progress.Num() > 0)
	{
		// The player has two hands: the last work reported is the one shown.
		const FHUDProgress& Work = Progress.Last();
		SetTextIfNew(ProgressLabel, Work.Label);
		SetBar(ProgressBar, Work.Ratio, GetAlertColor(Work.Alert));
	}
}

void UPlayerHUDWidget::RefreshRadio(const TArray<FHUDRadioLine>& Lines)
{
	FString Shown;
	for (const FHUDRadioLine& Line : Lines)
	{
		Shown += Line.Speaker.ToString() + TEXT(":") + Line.Text.ToString() + TEXT("|");
	}
	if (Shown == RadioShown)
	{
		return;
	}
	RadioShown = Shown;

	const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
	const int32 Font = Settings->FontSize;
	const auto AddText = [this](const FText& Text, int32 Size, bool bBold, const FLinearColor& Color, float SpaceAbove)
	{
		UTextBlock* Block = MakeText(Size, bBold, Color);
		Block->SetAutoWrapText(true);
		Block->SetJustification(ETextJustify::Right);
		Block->SetText(Text);
		if (UVerticalBoxSlot* LineSlot = RadioBox->AddChildToVerticalBox(Block))
		{
			LineSlot->SetHorizontalAlignment(HAlign_Fill);
			LineSlot->SetPadding(FMargin(0.f, Scaled(SpaceAbove), 0.f, 0.f));
		}
	};
	RadioBox->ClearChildren();
	AddText(GameText::Get(TEXT("HUD.Radio.Title"), LOCTEXT("RadioTitle", "Last messages")), Font - 1, false, Settings->TextColor.CopyWithNewOpacity(0.6f), 0.f);
	for (const FHUDRadioLine& Line : Lines)
	{
		if (!Line.Speaker.IsEmpty())
		{
			AddText(Line.Speaker, Font - 1, true, Line.SpeakerColor, 7.f);
		}
		AddText(Line.Text, Font, false, Settings->TextColor, Line.Speaker.IsEmpty() ? 7.f : 0.f);
	}
}

void UPlayerHUDWidget::RefreshNotices(const TArray<FHUDNotice>& Notices)
{
	FString Shown;
	for (const FHUDNotice& Notice : Notices)
	{
		Shown += Notice.Id.ToString() + FString::FromInt(static_cast<int32>(Notice.Alert)) + Notice.Text.ToString() + TEXT("|");
	}
	if (Shown == NoticesShown)
	{
		return;
	}
	NoticesShown = Shown;

	NoticeBox->ClearChildren();
	NoticePlates.Reset();
	for (const FHUDNotice& Notice : Notices)
	{
		UTextBlock* Block = MakeText(GetDefault<UPlayerHUDSettings>()->FontSize + 2, false, GetAlertColor(Notice.Alert));
		Block->SetJustification(ETextJustify::Center);
		Block->SetAutoWrapText(true);
		Block->SetText(MarkAlert(Notice.Text, Notice.Alert));
		USizeBox* Limit = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Limit->SetWidthOverride(Scaled(620.f));
		Limit->SetContent(Block);
		UBorder* Plate = MakePlate(Limit);
		Plate->SetVisibility(ESlateVisibility::Collapsed);
		if (UVerticalBoxSlot* PlateSlot = NoticeBox->AddChildToVerticalBox(Plate))
		{
			PlateSlot->SetHorizontalAlignment(HAlign_Center);
			PlateSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Scaled(8.f)));
		}
		NoticePlates.Add(Notice.Id, Plate);
	}
}

// ---- Fades ----

void UPlayerHUDWidget::RefreshOpacity_Implementation(UPlayerHUDSubsystem* HUD)
{
	if (!HUD)
	{
		return;
	}
	HurtShown = HUD->GetHurt();
	if (!BodyColumn)
	{
		return;
	}
	for (const TPair<FName, FPlayerHUDGaugeRow>& Entry : GaugeRows)
	{
		SetWidgetOpacity(Entry.Value.Row, HUD->GetElementOpacity(Entry.Key));
	}
	SetWidgetOpacity(WeaponPlate, HUD->GetElementOpacity(HUDElement::Weapon));
	SetWidgetOpacity(ObjectivePlate, HUD->GetElementOpacity(HUDElement::Objective));
	SetWidgetOpacity(RadioPlate, HUD->GetElementOpacity(HUDElement::Radio));
	SetWidgetOpacity(PromptPlate, HUD->GetElementOpacity(HUDElement::Prompt));
	SetWidgetOpacity(ProgressPlate, HUD->GetProgressOpacity());
	for (const TPair<FName, TObjectPtr<UBorder>>& Entry : NoticePlates)
	{
		SetWidgetOpacity(Entry.Value, HUD->GetNoticeOpacity(Entry.Key));
	}
}

int32 UPlayerHUDWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (HurtShown > 0.01f)
	{
		// Strips from the edges inwards, each one fainter: a gradient without any texture.
		constexpr int32 Strips = 24;
		static const FSlateColorBrush Plain(FLinearColor::White);
		const UPlayerHUDSettings* Settings = GetDefault<UPlayerHUDSettings>();
		const FVector2f Size(AllottedGeometry.GetLocalSize());
		const float Depth = Size.Y * 0.28f;
		const float Thickness = Depth / Strips;
		++LayerId;
		const auto Draw = [&](const FVector2f& Position, const FVector2f& Extent, float Opacity)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(Extent, FSlateLayoutTransform(Position)),
				&Plain, ESlateDrawEffect::None, Settings->HurtColor.CopyWithNewOpacity(Opacity));
		};
		for (int32 Index = 0; Index < Strips; ++Index)
		{
			const float Near = 1.f - (Index + 0.5f) / Strips;
			const float Opacity = HurtShown * Settings->MaxHurtOpacity * Near * Near;
			const float Inset = Index * Thickness;
			Draw(FVector2f(0.f, Inset), FVector2f(Size.X, Thickness), Opacity);
			Draw(FVector2f(0.f, Size.Y - Inset - Thickness), FVector2f(Size.X, Thickness), Opacity);
			Draw(FVector2f(Inset, 0.f), FVector2f(Thickness, Size.Y), Opacity);
			Draw(FVector2f(Size.X - Inset - Thickness, 0.f), FVector2f(Thickness, Size.Y), Opacity);
		}
	}
	return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}

#undef LOCTEXT_NAMESPACE
