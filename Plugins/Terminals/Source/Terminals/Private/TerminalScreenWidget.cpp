#include "TerminalScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "TerminalView.h"

TSharedRef<SWidget> UTerminalScreenWidget::RebuildWidget()
{
	// A Widget Blueprint with its own layout keeps it; the bare C++ class builds one.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		View = WidgetTree->ConstructWidget<UTerminalView>(UTerminalView::StaticClass(), TEXT("View"));
		WidgetTree->RootWidget = View;
	}
	return Super::RebuildWidget();
}

void UTerminalScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (View)
	{
		View->SetSession(Session);
	}
}

void UTerminalScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (View)
	{
		View->InvalidateScreen();
	}
}

void UTerminalScreenWidget::SetSession(UTerminalSession* InSession)
{
	Session = InSession;
	if (View)
	{
		View->SetSession(Session);
	}
}
