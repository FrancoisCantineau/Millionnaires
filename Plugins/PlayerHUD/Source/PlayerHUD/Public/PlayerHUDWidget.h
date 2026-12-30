#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "PlayerHUDTypes.h"
#include "PlayerHUDWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UHorizontalBoxSlot;
class UImage;
class UPlayerHUDSubsystem;
class USizeBox;
class UTextBlock;
class UVerticalBox;

/** A thin bar made of two plain images whose widths share the box. */
USTRUCT()
struct PLAYERHUD_API FPlayerHUDBar
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Box = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Fill = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> FillSlot = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> RestSlot = nullptr;
};

/** Widgets of one gauge. */
USTRUCT()
struct PLAYERHUD_API FPlayerHUDGaugeRow
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Row = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Value = nullptr;

	UPROPERTY(Transient)
	FPlayerHUDBar Bar;
};

/**
 * Draws what UPlayerHUDSubsystem knows. The bare C++ class builds a sober layout by itself: body bottom
 * left, hands bottom right, objective top left, radio top right, notices top centre, prompt under the
 * centre. A Widget Blueprint based on it with its own root widget draws its own, by overriding
 * RefreshContent (ten times a second) and RefreshOpacity (each frame).
 */
UCLASS()
class PLAYERHUD_API UPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Texts, bars and colours. */
	UFUNCTION(BlueprintNativeEvent, Category = "HUD")
	void RefreshContent(UPlayerHUDSubsystem* HUD);

	/** Fades: UPlayerHUDSubsystem::GetElementOpacity and the like. */
	UFUNCTION(BlueprintNativeEvent, Category = "HUD")
	void RefreshOpacity(UPlayerHUDSubsystem* HUD);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	// Building blocks
	UTextBlock* MakeText(int32 Size, bool bBold, const FLinearColor& Color) const;
	/** The dark plate of the player's choice, or nothing visible. */
	UBorder* MakePlate(UWidget* Content) const;
	FPlayerHUDBar MakeBar(float Width) const;
	void SetBar(const FPlayerHUDBar& Bar, float Ratio, const FLinearColor& Color) const;

	void RefreshGauges(const UPlayerHUDSubsystem& HUD, EHUDSide Side, UVerticalBox* Column);
	void RefreshWeapon(const FHUDWeapon& Weapon);
	void RefreshObjective(const FHUDObjective& Objective);
	void RefreshPrompt(const FHUDPrompt& Prompt, const TArray<FHUDProgress>& Progress);
	void RefreshRadio(const TArray<FHUDRadioLine>& Lines);
	void RefreshNotices(const TArray<FHUDNotice>& Notices);

	float Scaled(float Units) const;
	static FLinearColor GetAlertColor(EHUDAlert Alert);
	/** The text with a sign for its alert, if the player asked for signs. */
	static FText MarkAlert(const FText& Text, EHUDAlert Alert);
	static void SetTextIfNew(UTextBlock* Block, const FText& Text);
	static void SetWidgetOpacity(UWidget* Target, float Opacity);

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> BodyColumn;

	/** The weapon stays under the gauges of the hands. */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> GearColumn;

	UPROPERTY(Transient)
	TMap<FName, FPlayerHUDGaugeRow> GaugeRows;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> WeaponPlate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeaponName;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeaponStatus;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeaponAmmo;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeaponReserve;

	UPROPERTY(Transient)
	FPlayerHUDBar WeaponBar;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ObjectivePlate;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ObjectiveBox;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> RadioPlate;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> RadioBox;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> NoticeBox;

	/** One per notice shown, in NoticeBox. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UBorder>> NoticePlates;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PromptPlate;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PromptKeyPlate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptKey;

	/** Picture of the key, in place of the plate. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> PromptIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ProgressPlate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ProgressLabel;

	UPROPERTY(Transient)
	FPlayerHUDBar ProgressBar;

	/** What the lists show, to rebuild them only when it changes. */
	FString ObjectiveShown;
	FString RadioShown;
	FString NoticesShown;

	float HurtShown = 0.f;
};
