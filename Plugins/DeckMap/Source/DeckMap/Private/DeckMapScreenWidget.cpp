#include "DeckMapScreenWidget.h"
#include "Text/GameTextSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DeckMapDefinition.h"
#include "DeckMapSubsystem.h"
#include "DeckMapTags.h"
#include "Misc/App.h"
#include "Styling/CoreStyle.h"
#include "DeckMapSettings.h"

#define LOCTEXT_NAMESPACE "DeckMap"

namespace DeckMapScreenTexts
{
	static FText Pick(const FText& Value, const TCHAR* Key, const FText& Default)
	{
		return Value.IsEmpty() ? GameText::Get(Key, Default) : Value;
	}
}

FText UDeckMapScreenWidget::GetTitleText() const { return DeckMapScreenTexts::Pick(Title, TEXT("DeckMap.Title"), LOCTEXT("ScreenTitle", "MAP")); }
FText UDeckMapScreenWidget::GetNoObjectiveText() const { return DeckMapScreenTexts::Pick(NoObjectiveText, TEXT("DeckMap.NoObjective"), LOCTEXT("NoObjective", "No current objective.")); }
FText UDeckMapScreenWidget::GetNoRouteText() const { return DeckMapScreenTexts::Pick(NoRouteText, TEXT("DeckMap.NoRoute"), LOCTEXT("NoRoute", "No known route from here.")); }
FText UDeckMapScreenWidget::GetOffMapText() const { return DeckMapScreenTexts::Pick(OffMapText, TEXT("DeckMap.OffMap"), LOCTEXT("OffMap", "Position unknown on this map.")); }
FText UDeckMapScreenWidget::GetNoSelectionText() const { return DeckMapScreenTexts::Pick(NoSelectionText, TEXT("DeckMap.NoSelection"), LOCTEXT("NoSelection", "Select a room.")); }

TSharedRef<SWidget> UDeckMapScreenWidget::RebuildWidget()
{
	// A Widget Blueprint with its own layout keeps it; the bare C++ class builds one.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		ApplyProjectDefaults();
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

UTextBlock* UDeckMapScreenWidget::MakeText(UPanelWidget* Parent, const FText& Text, int32 Size, bool bBold, const FLinearColor& Color)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(Text);
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetAutoWrapText(true);
	if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(Parent->AddChild(Block)))
	{
		VSlot->SetPadding(FMargin(0.f, 2.f));
	}
	return Block;
}

void UDeckMapScreenWidget::BuildDefaultLayout()
{
	UBorder* Root = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Root"));
	Root->SetBrushColor(Style.Background);
	Root->SetPadding(FMargin(0.f));
	WidgetTree->RootWidget = Root;

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	Root->SetContent(Row);

	MapView = WidgetTree->ConstructWidget<UDeckMapView>(UDeckMapView::StaticClass(), TEXT("MapView"));
	MapView->Map = Map;
	MapView->Style = Style;
	MapView->HiddenMarkerSources = HiddenMarkerSources;
	if (UHorizontalBoxSlot* MapSlot = Row->AddChildToHorizontalBox(MapView))
	{
		FSlateChildSize Fill(ESlateSizeRule::Fill);
		Fill.Value = 0.7f;
		MapSlot->SetSize(Fill);
	}

	UBorder* Side = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Side"));
	Side->SetBrushColor(FLinearColor(Style.Background.R * 2.2f + 0.01f, Style.Background.G * 2.2f + 0.01f, Style.Background.B * 2.2f + 0.015f, 1.f));
	Side->SetPadding(FMargin(18.f, 16.f));
	if (UHorizontalBoxSlot* SideSlot = Row->AddChildToHorizontalBox(Side))
	{
		FSlateChildSize Fill(ESlateSizeRule::Fill);
		Fill.Value = 0.3f;
		SideSlot->SetSize(Fill);
	}

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Side->SetContent(Column);

	const FLinearColor Accent = Style.Accent;
	const FLinearColor Dim = Style.TextDim;
	const FLinearColor Text = Style.Text;
	const int32 Base = Style.FontSize;

	TitleText = MakeText(Column, GetTitleText(), Base + 5, true, Accent);
	DeckText = MakeText(Column, FText::GetEmpty(), Base + 1, false, Dim);
	MakeText(Column, FText::GetEmpty(), 6, false, Dim);
	MakeText(Column, GameText::Get(TEXT("DeckMap.ObjectiveHeader"), LOCTEXT("ObjectiveHeader", "OBJECTIVE")), Base - 1, true, Dim);
	ObjectiveText = MakeText(Column, GetNoObjectiveText(), Base + 2, true, Text);
	MakeText(Column, FText::GetEmpty(), 6, false, Dim);
	MakeText(Column, GameText::Get(TEXT("DeckMap.RouteHeader"), LOCTEXT("RouteHeader", "ROUTE")), Base - 1, true, Dim);
	RouteText = MakeText(Column, FText::GetEmpty(), Base, false, Text);
	MakeText(Column, FText::GetEmpty(), 6, false, Dim);
	MakeText(Column, GameText::Get(TEXT("DeckMap.SelectionHeader"), LOCTEXT("RoomHeader", "SELECTION")), Base - 1, true, Dim);
	RoomText = MakeText(Column, GetNoSelectionText(), Base, false, Text);

	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SidePanel"));
	if (UVerticalBoxSlot* PanelSlot = Column->AddChildToVerticalBox(Panel))
	{
		PanelSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
		PanelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	SidePanel = Panel;
}

void UDeckMapScreenWidget::ApplyProjectDefaults()
{
	const UDeckMapSettings* Settings = GetDefault<UDeckMapSettings>();
	if (!Map && Settings)
	{
		Map = Settings->DefaultMap.LoadSynchronous();
	}
	if (!SidePanelClass && Settings && !Settings->DefaultSidePanelClass.IsNull())
	{
		SidePanelClass = Settings->DefaultSidePanelClass.LoadSynchronous();
	}
}

void UDeckMapScreenWidget::NativeConstruct()
{
	ApplyProjectDefaults();
	Super::NativeConstruct();

	if (MapView)
	{
		// The screen's settings win over the ones of a designed MapView, when set.
		if (Map)
		{
			MapView->Map = Map;
		}
		MapView->Style = Style;
		MapView->HiddenMarkerSources = HiddenMarkerSources;
		MapView->SynchronizeProperties();
	}
	if (TitleText)
	{
		TitleText->SetText(GetTitleText());
	}
	if (SidePanel && SidePanelClass && !bSidePanelAdded)
	{
		if (UUserWidget* Extra = CreateWidget<UUserWidget>(this, SidePanelClass))
		{
			SidePanel->AddChild(Extra);
			bSidePanelAdded = true;
		}
	}
	RefreshTexts();
}

void UDeckMapScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	TextTimer -= InDeltaTime;
	if (TextTimer <= 0.f)
	{
		TextTimer = TextRefreshInterval;
		RefreshTexts();
	}
}

void UDeckMapScreenWidget::RefreshTexts()
{
	UDeckMapSubsystem* Sub = UDeckMapSubsystem::Get(this);
	UDeckMapDefinition* Shown = MapView ? MapView->GetCurrentMap() : Map.Get();

	if (DeckText)
	{
		FString Line;
		if (Shown)
		{
			Line = Shown->DisplayName.ToString();
		}
		if (MapView && Shown && Shown->Decks.Num() > 1)
		{
			Line += (Line.IsEmpty() ? TEXT("") : TEXT("  \u00B7  ")) + MapView->GetFocusedDeckName().ToString();
		}
		DeckText->SetText(FText::FromString(Line));
	}

	if (ObjectiveText)
	{
		FDeckMapRouteTarget Target;
		ObjectiveText->SetText(Sub && Sub->GetRouteTarget(Target) && !Target.Label.IsEmpty() ? Target.Label : GetNoObjectiveText());
	}

	if (RouteText)
	{
		FString Text;
		const FDeckMapRoomRef Here = MapView ? MapView->GetPlayerRoom() : FDeckMapRoomRef();
		if (!Here.IsValid())
		{
			Text = GetOffMapText().ToString();
		}
		else
		{
			Text = FString::Printf(TEXT("%s  \u2014  %s"), *Here.Name.ToString(), *Here.DeckName.ToString());
			FDeckMapRouteTarget Target;
			if (Sub && Sub->GetRouteTarget(Target))
			{
				const TArray<FDeckMapRoomRef> Route = MapView->GetRoute();
				if (Route.Num() < 2)
				{
					Text += TEXT("\n") + (Route.Num() == 1 ? GameText::Get(TEXT("DeckMap.Arrived"), LOCTEXT("Arrived", "You are here.")).ToString() : GetNoRouteText().ToString());
				}
				else
				{
					const int32 MaxSteps = 9;
					for (int32 i = 1; i < Route.Num() && i <= MaxSteps; ++i)
					{
						const bool bDeckChange = Route[i].DeckIndex != Route[i - 1].DeckIndex;
						Text += FString::Printf(TEXT("\n%s %s"), bDeckChange ? TEXT("\u21C5") : TEXT("\u203A"), *Route[i].Name.ToString());
						if (bDeckChange)
						{
							Text += FString::Printf(TEXT("  (%s)"), *Route[i].DeckName.ToString());
						}
					}
					if (Route.Num() - 1 > MaxSteps)
					{
						Text += FString::Printf(TEXT("\n\u2026 %s"), *Route.Last().Name.ToString());
					}
				}
			}
		}
		RouteText->SetText(FText::FromString(Text));
	}

	if (RoomText)
	{
		const FDeckMapRoomRef Selected = MapView ? MapView->GetSelectedRoom() : FDeckMapRoomRef();
		if (!Selected.IsValid())
		{
			RoomText->SetText(GetNoSelectionText());
		}
		else
		{
			FString Text = FString::Printf(TEXT("%s  \u2014  %s"), *Selected.Name.ToString(), *Selected.DeckName.ToString());
			if (Sub && Shown)
			{
				const FDeckMapZoneState State = Sub->GetRoomState(*Shown, Selected.RoomId);
				for (const FText& Note : State.Notes)
				{
					Text += TEXT("\n! ") + Note.ToString();
				}
			}
			for (const FDeckMapMarker& Marker : MapView->GetSelectedRoomMarkers())
			{
				Text += TEXT("\n\u2022 ") + Marker.Label.ToString();
				if (!Marker.Detail.IsEmpty())
				{
					Text += TEXT(" \u2014 ") + Marker.Detail.ToString();
				}
			}
			if (const FDeckMapRoom* Room = Shown ? Shown->FindRoom(Selected.RoomId) : nullptr)
			{
				if (!Room->DetailMap.IsNull())
				{
					Text += TEXT("\n") + GameText::Get(TEXT("DeckMap.OpenDetail"), LOCTEXT("OpenDetail", "Click again to open the detailed map.")).ToString();
				}
			}
			RoomText->SetText(FText::FromString(Text));
		}
	}
}

void UDeckMapScreenWidget::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (!MapView)
	{
		return;
	}

	if (Tag == DeckMapTags::Action_Map_Orbit)
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		MapView->Orbit(static_cast<float>(Axis.X) * OrbitSpeed, static_cast<float>(-Axis.Y) * OrbitSpeed);
	}
	else if (Tag == DeckMapTags::Action_Map_Pan)
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		MapView->Pan(FVector2D(Axis.X, -Axis.Y) * PanSpeed);
	}
	else if (Tag == DeckMapTags::Action_Map_Zoom)
	{
		const float Axis = Value.Get<float>();
		if (!FMath::IsNearlyZero(Axis))
		{
			MapView->Zoom(FMath::Pow(1.12f, Axis));
		}
	}
	else if (Tag == DeckMapTags::Action_Map_RotateLeft || Tag == DeckMapTags::Action_Map_RotateRight
		|| Tag == DeckMapTags::Action_Map_ZoomIn || Tag == DeckMapTags::Action_Map_ZoomOut)
	{
		// Held keys: Triggered comes every frame while down.
		if (TriggerEvent != ETriggerEvent::Triggered && TriggerEvent != ETriggerEvent::Started)
		{
			return;
		}
		const float Dt = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.1f);
		if (Tag == DeckMapTags::Action_Map_RotateLeft)
		{
			MapView->Orbit(-HeldRotateSpeed * Dt, 0.f);
		}
		else if (Tag == DeckMapTags::Action_Map_RotateRight)
		{
			MapView->Orbit(HeldRotateSpeed * Dt, 0.f);
		}
		else
		{
			const float Rate = FMath::Pow(HeldZoomSpeed, Dt);
			MapView->Zoom(Tag == DeckMapTags::Action_Map_ZoomIn ? Rate : 1.f / Rate);
		}
		return;
	}
	else if (Tag == DeckMapTags::Action_Map_DeckUp && DeckUpPress.IsNewPress(TriggerEvent))
	{
		MapView->FocusDeckUp();
	}
	else if (Tag == DeckMapTags::Action_Map_DeckDown && DeckDownPress.IsNewPress(TriggerEvent))
	{
		MapView->FocusDeckDown();
	}
	else if (Tag == DeckMapTags::Action_Map_ToggleAllDecks && TogglePress.IsNewPress(TriggerEvent))
	{
		MapView->ToggleAllDecks();
	}
	else if (Tag == DeckMapTags::Action_Map_NextTarget && NextPress.IsNewPress(TriggerEvent))
	{
		MapView->CycleSelection(1);
	}
	else if (Tag == DeckMapTags::Action_Map_PreviousTarget && PreviousPress.IsNewPress(TriggerEvent))
	{
		MapView->CycleSelection(-1);
	}
	else if (Tag == DeckMapTags::Action_Map_Confirm && ConfirmPress.IsNewPress(TriggerEvent))
	{
		MapView->ConfirmSelection();
	}
	else if (Tag == DeckMapTags::Action_Map_Back && BackPress.IsNewPress(TriggerEvent))
	{
		if (!MapView->Back())
		{
			MapView->FocusPlayer();
		}
	}
	else
	{
		return;
	}
	RefreshTexts();
}

#undef LOCTEXT_NAMESPACE
