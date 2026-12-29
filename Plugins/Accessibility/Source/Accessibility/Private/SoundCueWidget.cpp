#include "SoundCueWidget.h"

#include "AccessibilitySettings.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace SoundCueWidgetPrivate
{
	constexpr float SideMargin = 48.f;
	constexpr float PlateOpacity = 0.65f;

	static FLinearColor GetColor(ESoundCueKind Kind)
	{
		const UAccessibilitySettings* Settings = GetDefault<UAccessibilitySettings>();
		return Kind == ESoundCueKind::Danger ? Settings->DangerColor : Kind == ESoundCueKind::Alert ? Settings->AlertColor : Settings->AmbientColor;
	}
}

int32 USoundCueWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const UWorld* World = GetWorld();
	if (Lines.IsEmpty() || !World || (World->IsPaused() && !bExample) || !FSlateApplication::IsInitialized())
	{
		return LayerId;
	}

	static const FSlateColorBrush Plain(FLinearColor::White);
	const float Scale = FMath::Clamp(GetDefault<UAccessibilityPreferences>()->SoundCueSize, 0.7f, 2.f);
	const int32 FontSize = FMath::RoundToInt(GetDefault<UAccessibilitySettings>()->FontSize * Scale);
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(FName(TEXT("Bold")), FontSize);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2f Size(AllottedGeometry.GetLocalSize());

	const float LineHeight = Measure->GetMaxCharacterHeight(Font);
	const float Inset = 6.f * Scale;
	const float PlateHeight = LineHeight + Inset * 2.f;
	const float ArrowWidth = PlateHeight;
	const float Step = PlateHeight + 6.f * Scale;
	float Y = Size.Y * 0.5f - Lines.Num() * Step * 0.5f;

	for (const FSoundCueLine& Line : Lines)
	{
		// The sign says danger without its colour.
		const FString Text = (Line.Kind == ESoundCueKind::Danger ? TEXT("! ") : TEXT("")) + Line.Text.ToString();
		const FVector2f TextSize(Measure->Measure(Text, Font));
		const float Width = ArrowWidth + TextSize.X + Inset * 2.f;
		const float X = bExample ? Size.X - SoundCueWidgetPrivate::SideMargin - Width : SoundCueWidgetPrivate::SideMargin;
		const FLinearColor Color = SoundCueWidgetPrivate::GetColor(Line.Kind).CopyWithNewOpacity(Line.Opacity);

		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2f(Width, PlateHeight), FSlateLayoutTransform(FVector2f(X, Y))),
			&Plain, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, SoundCueWidgetPrivate::PlateOpacity * Line.Opacity));

		if (Line.bArrow)
		{
			// Up = ahead of the player.
			const FVector2f Centre(X + ArrowWidth * 0.5f, Y + PlateHeight * 0.5f);
			const float Radius = PlateHeight * 0.32f;
			float Sin = 0.f;
			float Cos = 1.f;
			FMath::SinCos(&Sin, &Cos, FMath::DegreesToRadians(Line.Angle));
			const auto Turn = [&](float Right, float Up)
			{
				return Centre + FVector2f(Right * Cos + Up * Sin, Right * Sin - Up * Cos) * Radius;
			};
			const float Thickness = FMath::Max(2.f, 2.5f * Scale);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(),
				TArray<FVector2f>{ Turn(-0.7f, 0.2f), Turn(0.f, 1.f), Turn(0.7f, 0.2f) }, ESlateDrawEffect::None, Color, true, Thickness);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(),
				TArray<FVector2f>{ Turn(0.f, 1.f), Turn(0.f, -1.f) }, ESlateDrawEffect::None, Color, true, Thickness);
		}

		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(FVector2f(X + ArrowWidth, Y + Inset))),
			Text, Font, ESlateDrawEffect::None, Color);
		Y += Step;
	}
	return LayerId + 2;
}
