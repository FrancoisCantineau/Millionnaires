#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/InputReceiverInterface.h"
#include "DeckMapView.h"
#include "DeckMapScreenWidget.generated.h"

class UDeckMapDefinition;
class UPanelWidget;
class UTextBlock;

/**
 * A ready-made map screen: the 3D map on the left; on the right where you are, the current
 * objective, the way to it step by step (with deck changes), the selected room and its markers,
 * and an optional panel of yours (the quest journal).
 *
 * Use it as is (pick the class on a screen and set its Map in a child Blueprint), or make a
 * Widget Blueprint from it with your own layout: name the widgets MapView, ObjectiveText,
 * RouteText, RoomText, DeckText, TitleText, SidePanel and they are filled (all optional).
 *
 * Takes forwarded input (IInputReceiverInterface, Action.Map.* tags), so a world screen with no
 * mouse can be driven with the keys of the context it pushes.
 */
UCLASS(meta = (DisplayName = "Deck Map Screen"))
class DECKMAP_API UDeckMapScreenWidget : public UUserWidget, public IInputReceiverInterface
{
	GENERATED_BODY()

public:
	/** Map shown. Empty = Project Settings > Deck Map > Default Map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	TObjectPtr<UDeckMapDefinition> Map;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	FDeckMapStyle Style;

	/** Marker sources not shown on this screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	TArray<FName> HiddenMarkerSources;

	/** Added under the texts (e.g. the quest journal widget). Empty = Project Settings > Deck Map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	TSubclassOf<UUserWidget> SidePanelClass;

	// Texts: empty = the game text DeckMap.<Name> (Project Settings > Game Texts), else English.

	/** Empty = DeckMap.Title ("MAP"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Texts")
	FText Title;

	/** Empty = DeckMap.NoObjective ("No current objective."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Texts")
	FText NoObjectiveText;

	/** Empty = DeckMap.NoRoute ("No known route from here."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Texts")
	FText NoRouteText;

	/** Empty = DeckMap.OffMap ("Position unknown on this map."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Texts")
	FText OffMapText;

	/** Empty = DeckMap.NoSelection ("Select a room."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Texts")
	FText NoSelectionText;

	/** The texts above, resolved (own value, else game text, else English). */
	FText GetTitleText() const;
	FText GetNoObjectiveText() const;
	FText GetNoRouteText() const;
	FText GetOffMapText() const;
	FText GetNoSelectionText() const;

	/** Degrees per unit of the Action.Map.Orbit axis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Input")
	float OrbitSpeed = 1.5f;

	/** Degrees per second while Action.Map.RotateLeft/Right is held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Input")
	float HeldRotateSpeed = 90.f;

	/** Zoom factor per second while Action.Map.ZoomIn/Out is held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Input", meta = (ClampMin = "1.01"))
	float HeldZoomSpeed = 2.5f;

	/** Pixels per unit of the Action.Map.Pan axis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map|Input")
	float PanSpeed = 8.f;

	/** Seconds between two refreshes of the texts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map", meta = (ClampMin = "0.05"))
	float TextRefreshInterval = 0.25f;

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	UDeckMapView* GetMapView() const { return MapView; }

	/** Writes the texts now. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void RefreshTexts();

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UDeckMapView> MapView;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DeckText;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ObjectiveText;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RouteText;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoomText;

	UPROPERTY(BlueprintReadOnly, Category = "Deck Map", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> SidePanel;

private:
	void BuildDefaultLayout();
	void ApplyProjectDefaults();
	UTextBlock* MakeText(UPanelWidget* Parent, const FText& Text, int32 Size, bool bBold, const FLinearColor& Color);

	FInputPressFilter DeckUpPress;
	FInputPressFilter DeckDownPress;
	FInputPressFilter TogglePress;
	FInputPressFilter NextPress;
	FInputPressFilter PreviousPress;
	FInputPressFilter ConfirmPress;
	FInputPressFilter BackPress;

	float TextTimer = 0.f;
	bool bSidePanelAdded = false;
};
