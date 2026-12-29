#include "STerminalScreen.h"

#include "Comfort/PlayerComfort.h"
#include "TerminalSession.h"
#include "TerminalSettings.h"
#include "TerminalTypes.h"

#include "Engine/Texture.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"

namespace TerminalScreenDraw
{
	static FLinearColor WithAlpha(FLinearColor Color, float Alpha)
	{
		Color.A = FMath::Clamp(Alpha, 0.f, 1.f);
		return Color;
	}

	static const TCHAR* GarbleChars = TEXT("#%&@$*+=/\\|<>?~");
}

using namespace TerminalScreenDraw;

void STerminalScreen::Construct(const FArguments& InArgs)
{
	PictureBrush.DrawAs = ESlateBrushDrawType::Image;
}

void STerminalScreen::UpdateMetrics(const FVector2D& Area, int32 Columns, int32 Rows) const
{
	if (FMath::IsNearlyEqual(CachedForHeight, (float)Area.Y) && FMath::IsNearlyEqual(CachedForWidth, (float)Area.X)
		&& CachedColumns == Columns && CachedRows == Rows)
	{
		return;
	}
	CachedForHeight = (float)Area.Y;
	CachedForWidth = (float)Area.X;
	CachedColumns = Columns;
	CachedRows = Rows;

	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	CellHeight = (float)Area.Y / FMath::Max(1, Rows);
	const float CellWidth = (float)Area.X / FMath::Max(1, Columns);

	// Fit a monospaced font to the cells, measured at a reference size.
	FSlateFontInfo Reference = BaseFont;
	Reference.Size = 32;
	const float RefHeight = FMath::Max(1.f, (float)Measure->GetMaxCharacterHeight(Reference, 1.f));
	const float RefWidth = FMath::Max(1.f, (float)Measure->Measure(TEXT("M"), Reference, 1.f).X);
	const float Fit = FMath::Min(CellHeight * 0.9f / RefHeight, CellWidth / RefWidth);
	Font = BaseFont;
	Font.Size = FMath::Max(6, FMath::FloorToInt(32.f * Fit));
	CharWidth = FMath::Max(1.f, (float)Measure->Measure(TEXT("M"), Font, 1.f).X);
	TextHeight = (float)Measure->GetMaxCharacterHeight(Font, 1.f);
}

int32 STerminalScreen::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const UTerminalSession* S = Session.Get();
	const FTerminalTheme& Theme = S ? S->GetTheme() : UTerminalSettings::Get()->DefaultTheme;
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float Time = (float)FMath::Fmod(FPlatformTime::Seconds(), 3600.0);
	const FLinearColor Phosphor = Theme.GetPhosphor();
	const FLinearColor Background = Theme.GetBackground();
	const float Power = S ? S->GetPowerLevel() : 0.f;
	const float Signal = S ? S->GetSignalQuality() : 1.f;
	const float Bad = 1.f - Signal;

	auto Box = [&](int32 Layer, const FVector2D& Pos, const FVector2D& BoxSize, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, Layer,
			AllottedGeometry.ToPaintGeometry(FVector2f(BoxSize), FSlateLayoutTransform(FVector2f(Pos))),
			&WhiteBrush, ESlateDrawEffect::None, Color);
	};

	const int32 GlassLayer = LayerId;
	const int32 BackLayer = LayerId + 1;
	const int32 PictureLayer = LayerId + 2;
	const int32 BarLayer = LayerId + 3;
	const int32 GlowLayer = LayerId + 4;
	const int32 TextLayer = LayerId + 5;
	const int32 FxLayer = LayerId + 6;

	// Dead glass.
	Box(GlassLayer, FVector2D::ZeroVector, Size, FLinearColor(0.006f, 0.006f, 0.006f, 1.f));

	// Tube turning on / off: the picture opens from a bright horizontal line.
	const float Open = FMath::Clamp(Power * 1.25f, 0.f, 1.f);
	if (Open <= 0.001f || !S)
	{
		return FxLayer;
	}
	const FTerminalScreen& Screen = S->GetScreen();
	const float OpenHeight = FMath::Max(2.f, (float)Size.Y * Open * Open);
	const FVector2D OpenPos(0.f, (Size.Y - OpenHeight) * 0.5f);

	// Brightness wobble.
	const float Flicker = 1.f - Theme.Flicker * (0.5f + 0.5f * FMath::PerlinNoise1D(Time * 9.f)) - Theme.Flicker * 0.3f * FMath::Abs(FMath::Sin(Time * 377.f));
	const float Brightness = FMath::Clamp(PlayerComfort::SoftenFlash(Flicker, 1.f) * (0.75f + 0.25f * Signal), 0.f, 1.2f);

	Box(BackLayer, OpenPos, FVector2D(Size.X, OpenHeight), Background * (0.85f + 0.15f * Brightness));
	// Phosphor haze.
	Box(BackLayer, OpenPos, FVector2D(Size.X, OpenHeight), WithAlpha(Phosphor, 0.025f * Brightness));

	if (Open < 0.999f)
	{
		Box(FxLayer, FVector2D(0.f, Size.Y * 0.5f - 2.f), FVector2D(Size.X, 4.f), WithAlpha(FLinearColor::White, 1.f - Open));
		return FxLayer;
	}
	if (Screen.bOff)
	{
		return FxLayer;
	}

	// ---- Grid.
	const int32 Columns = FMath::Max(20, Theme.Columns);
	const int32 Rows = FMath::Max(8, Theme.Rows);
	const FVector2D Margin(Size.X * Theme.Margin.X, Size.Y * Theme.Margin.Y);
	const FVector2D Area = Size - Margin * 2.0;
	UpdateMetrics(Area, Columns, Rows);
	const float GlowOffset = FMath::Max(1.f, CharWidth * 0.09f);

	FRandomStream Random(FMath::FloorToInt(Time * 18.f));

	auto StyleColor = [&](ETerminalLineStyle Style) -> FLinearColor
	{
		switch (Style)
		{
		case ETerminalLineStyle::Dim: return WithAlpha(Phosphor * 0.62f, 0.9f * Brightness);
		case ETerminalLineStyle::Bright: return WithAlpha(Phosphor * 1.25f, 1.f);
		case ETerminalLineStyle::Alert: return WithAlpha(Phosphor * 1.2f, FMath::Fmod(Time, 0.8f) < 0.5f ? Brightness : 0.15f);
		default: return WithAlpha(Phosphor, 0.95f * Brightness);
		}
	};

	auto Garble = [&](FString Text) -> FString
	{
		if (Bad > 0.02f)
		{
			const float Chance = Bad * 0.12f;
			const int32 GarbleCount = FCString::Strlen(GarbleChars);
			for (int32 i = 0; i < Text.Len(); ++i)
			{
				if (Text[i] != TEXT(' ') && Random.FRand() < Chance)
				{
					Text[i] = GarbleChars[Random.RandRange(0, GarbleCount - 1)];
				}
			}
		}
		return Text;
	};

	// One row: optional inverse bar, glow, text, right text.
	auto DrawRow = [&](int32 Row, const FString& Text, ETerminalLineStyle Style, const FString& Right, ETerminalLineStyle RightStyle, int32 VisibleChars)
	{
		float X = (float)Margin.X;
		const float Y = (float)Margin.Y + Row * CellHeight + (CellHeight - TextHeight) * 0.5f;
		if (Bad > 0.05f && Random.FRand() < Bad * 0.3f)
		{
			X += (Random.FRand() - 0.5f) * CharWidth * 4.f * Bad;
		}
		const bool bInverse = Style == ETerminalLineStyle::Inverse;
		if (bInverse)
		{
			Box(BarLayer, FVector2D(X - CharWidth * 0.3f, (float)Margin.Y + Row * CellHeight), FVector2D(Area.X + CharWidth * 0.6f, CellHeight * 0.96f),
				WithAlpha(Phosphor, 0.92f * Brightness));
		}
		auto Paint = [&](const FString& Str, float PosX, ETerminalLineStyle LineStyle)
		{
			if (Str.IsEmpty())
			{
				return;
			}
			const FString Shown = Garble(Str);
			const FLinearColor Color = bInverse ? WithAlpha(Background, 1.f) : StyleColor(LineStyle);
			const FVector2D TextSize(Shown.Len() * CharWidth + CharWidth, CellHeight);
			if (!bInverse && Theme.Glow > 0.f)
			{
				const FLinearColor Glow = WithAlpha(Phosphor, Theme.Glow * 0.16f * Color.A);
				const FVector2D Offsets[4] = { FVector2D(GlowOffset, 0.f), FVector2D(-GlowOffset, 0.f), FVector2D(0.f, GlowOffset), FVector2D(0.f, -GlowOffset) };
				for (const FVector2D& Offset : Offsets)
				{
					FSlateDrawElement::MakeText(OutDrawElements, GlowLayer,
						AllottedGeometry.ToPaintGeometry(FVector2f(TextSize), FSlateLayoutTransform(FVector2f(FVector2D(PosX, Y) + Offset))),
						Shown, Font, ESlateDrawEffect::None, Glow);
				}
			}
			FSlateDrawElement::MakeText(OutDrawElements, TextLayer,
				AllottedGeometry.ToPaintGeometry(FVector2f(TextSize), FSlateLayoutTransform(FVector2f(PosX, Y))),
				Shown, Font, ESlateDrawEffect::None, Color);
		};

		const FString Left = VisibleChars >= Text.Len() ? Text : Text.Left(FMath::Max(0, VisibleChars));
		Paint(Left, X, Style);
		if (!Right.IsEmpty() && VisibleChars > Text.Len())
		{
			const int32 RightVisible = FMath::Min(Right.Len(), VisibleChars - Text.Len());
			const float RightX = X + (Columns - Right.Len()) * CharWidth;
			Paint(Right.Left(RightVisible), RightX, bInverse ? Style : RightStyle);
		}
	};

	// Header and footer bars.
	if (!Screen.Header.IsEmpty() || !Screen.HeaderRight.IsEmpty())
	{
		const int32 RightLen = Screen.HeaderRight.Len();
		FString Header = Screen.Header.Left(FMath::Max(0, Columns - RightLen - 1));
		DrawRow(0, Header, ETerminalLineStyle::Inverse, Screen.HeaderRight, ETerminalLineStyle::Inverse, MAX_int32);
	}

	// Camera picture in the body.
	if (UTexture* Picture = Screen.Picture.Get())
	{
		const FVector2D BodyPos(Margin.X, Margin.Y + CellHeight);
		const FVector2D BodySize(Area.X, CellHeight * (Rows - 2));
		const float Aspect = 4.f / 3.f;
		FVector2D PicSize = BodySize;
		if (PicSize.X / FMath::Max(1.0, PicSize.Y) > Aspect) { PicSize.X = PicSize.Y * Aspect; } else { PicSize.Y = PicSize.X / Aspect; }
		const FVector2D PicPos = BodyPos + (BodySize - PicSize) * 0.5;
		PictureBrush.SetResourceObject(Picture);
		PictureBrush.ImageSize = FVector2D(Picture->GetSurfaceWidth(), Picture->GetSurfaceHeight());
		const FLinearColor Tint = FLinearColor::LerpUsingHSV(FLinearColor::White, Phosphor, 0.55f) * (0.9f * Brightness);
		FSlateDrawElement::MakeBox(OutDrawElements, PictureLayer,
			AllottedGeometry.ToPaintGeometry(FVector2f(PicSize), FSlateLayoutTransform(FVector2f(PicPos))),
			&PictureBrush, ESlateDrawEffect::None, WithAlpha(Tint, 1.f));
	}

	// Body with the typed-out reveal.
	int32 Budget = FMath::FloorToInt(S->GetRevealedChars());
	for (int32 i = 0; i < Screen.Lines.Num() && i < Rows - 2; ++i)
	{
		const FTerminalLine& Line = Screen.Lines[i];
		const int32 LineChars = Line.Text.Len() + Line.RightText.Len() + 1;
		const int32 Visible = FMath::Clamp(Budget, 0, LineChars);
		DrawRow(i + 1, Line.Text, Line.Style, Line.RightText, Line.RightStyle, Visible);
		Budget -= LineChars;
	}

	// Cursor (once everything is typed out).
	const bool bRevealed = S->GetRevealedChars() >= Screen.CountBodyChars();
	if (bRevealed && Screen.CursorLine >= 0 && FMath::Fmod(Time, 1.06f) < 0.6f)
	{
		const float X = (float)Margin.X + FMath::Clamp(Screen.CursorColumn, 0, Columns - 1) * CharWidth;
		const float Y = (float)Margin.Y + (Screen.CursorLine + 1) * CellHeight + CellHeight * 0.08f;
		Box(TextLayer, FVector2D(X, Y), FVector2D(CharWidth * 0.9f, CellHeight * 0.84f), WithAlpha(Phosphor, 0.9f * Brightness));
	}

	if (!Screen.Footer.IsEmpty())
	{
		DrawRow(Rows - 1, Screen.Footer.Left(Columns), ETerminalLineStyle::Inverse, FString(), ETerminalLineStyle::Inverse, MAX_int32);
	}

	// ---- CRT effects over everything.
	if (Theme.Scanlines > 0.f)
	{
		const FLinearColor Line = FLinearColor(0.f, 0.f, 0.f, Theme.Scanlines * 0.5f);
		const float Step = FMath::Max(2.f, (float)Size.Y / 256.f);
		for (float Y = 0.f; Y < Size.Y; Y += Step)
		{
			Box(FxLayer, FVector2D(0.f, Y), FVector2D(Size.X, Step * 0.45f), Line);
		}
	}
	if (Theme.RollingBand > 0.f)
	{
		const float Band = (float)Size.Y * 0.09f;
		const float Y = (FMath::Fmod(Time * 0.11f, 1.3f) - 0.15f) * (float)Size.Y;
		Box(FxLayer, FVector2D(0.f, Y), FVector2D(Size.X, Band), WithAlpha(Phosphor, Theme.RollingBand * 0.045f));
	}
	const float NoiseAmount = Theme.Noise + Bad * 0.9f;
	if (NoiseAmount > 0.f)
	{
		const int32 Count = FMath::Min(1500, FMath::RoundToInt(NoiseAmount * (float)(Size.X * Size.Y) / 900.f));
		const float Dot = FMath::Max(1.f, (float)Size.Y / 400.f);
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector2D Pos(Random.FRand() * Size.X, Random.FRand() * Size.Y);
			Box(FxLayer, Pos, FVector2D(Dot * (1.f + Random.FRand() * 2.f), Dot), WithAlpha(Phosphor, Random.FRand() * 0.35f));
		}
		if (Bad > 0.3f)
		{
			// Torn bands.
			const int32 Tears = FMath::RoundToInt(Bad * 4.f);
			for (int32 i = 0; i < Tears; ++i)
			{
				const float Y = Random.FRand() * Size.Y;
				Box(FxLayer, FVector2D(0.f, Y), FVector2D(Size.X, Dot * (2.f + Random.FRand() * 6.f)), WithAlpha(Phosphor, 0.08f + Random.FRand() * 0.15f));
			}
		}
	}
	if (Theme.Vignette > 0.f)
	{
		const int32 Steps = 12;
		const float Thick = FMath::Min(Size.X, Size.Y) * 0.012f;
		for (int32 i = 0; i < Steps; ++i)
		{
			const float Alpha = Theme.Vignette * 0.16f * (1.f - (float)i / Steps);
			const FLinearColor Dark(0.f, 0.f, 0.f, Alpha);
			const float Inset = i * Thick;
			Box(FxLayer, FVector2D(Inset, Inset), FVector2D(Size.X - Inset * 2.f, Thick), Dark);
			Box(FxLayer, FVector2D(Inset, Size.Y - Inset - Thick), FVector2D(Size.X - Inset * 2.f, Thick), Dark);
			Box(FxLayer, FVector2D(Inset, Inset + Thick), FVector2D(Thick, Size.Y - Inset * 2.f - Thick * 2.f), Dark);
			Box(FxLayer, FVector2D(Size.X - Inset - Thick, Inset + Thick), FVector2D(Thick, Size.Y - Inset * 2.f - Thick * 2.f), Dark);
		}
	}
	return FxLayer;
}
