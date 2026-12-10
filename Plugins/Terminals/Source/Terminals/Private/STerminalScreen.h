#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

class UTerminalSession;
struct FTerminalTheme;

/**
 * Draws a terminal session as an old CRT: phosphor text on a grid, glow, scanlines, flicker,
 * rolling band, static, dark corners, tube turning on and off, garbled letters and jitter when
 * the signal is bad, camera pictures tinted by the phosphor.
 */
class STerminalScreen : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STerminalScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetSession(UTerminalSession* InSession) { Session = InSession; }
	void SetFont(const FSlateFontInfo& InFont) { BaseFont = InFont; CachedForHeight = -1.f; }

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D(1024.f, 768.f); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void UpdateMetrics(const FVector2D& Area, int32 Columns, int32 Rows) const;

	TWeakObjectPtr<UTerminalSession> Session;
	FSlateFontInfo BaseFont;
	FSlateColorBrush WhiteBrush = FSlateColorBrush(FLinearColor::White);
	mutable FSlateBrush PictureBrush;

	// Font fitted to the grid, recomputed when the size changes.
	mutable FSlateFontInfo Font;
	mutable float CachedForHeight = -1.f;
	mutable float CachedForWidth = -1.f;
	mutable int32 CachedColumns = 0;
	mutable int32 CachedRows = 0;
	mutable float CharWidth = 10.f;
	mutable float CellHeight = 20.f;
	mutable float TextHeight = 18.f;
};
