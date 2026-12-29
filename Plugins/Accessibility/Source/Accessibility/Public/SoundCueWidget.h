#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SoundCueSubsystem.h"
#include "SoundCueWidget.generated.h"

/** Draws the sounds written on screen, on the left at mid-height. All in C++, no asset. */
UCLASS()
class ACCESSIBILITY_API USoundCueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TArray<FSoundCueLine> Lines;

	/** Drawn during the pause, on the right: a menu hides the left. */
	bool bExample = false;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
};
