#include "TerminalView.h"

#include "STerminalScreen.h"
#include "TerminalSettings.h"

#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "Terminals"

namespace TerminalViewPrivate
{
	static FSlateFontInfo MakeTerminalFont()
	{
		const UTerminalSettings* Settings = UTerminalSettings::Get();
		if (UFont* Custom = Settings->Font.LoadSynchronous())
		{
			return FSlateFontInfo(Custom, 20, Settings->FontTypeface);
		}
		return FCoreStyle::GetDefaultFontStyle("Mono", 20);
	}
}

TSharedRef<SWidget> UTerminalView::RebuildWidget()
{
	MyScreen = SNew(STerminalScreen);
	MyScreen->SetFont(TerminalViewPrivate::MakeTerminalFont());
	MyScreen->SetSession(Session);
	return MyScreen.ToSharedRef();
}

void UTerminalView::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyScreen.Reset();
}

void UTerminalView::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyScreen.IsValid())
	{
		MyScreen->SetSession(Session);
	}
}

void UTerminalView::SetSession(UTerminalSession* InSession)
{
	Session = InSession;
	if (MyScreen.IsValid())
	{
		MyScreen->SetSession(Session);
	}
}

void UTerminalView::InvalidateScreen()
{
	if (MyScreen.IsValid())
	{
		MyScreen->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

#if WITH_EDITOR
const FText UTerminalView::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Terminals");
}
#endif

#undef LOCTEXT_NAMESPACE
