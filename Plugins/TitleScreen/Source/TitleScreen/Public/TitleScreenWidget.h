#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleScreenWidget.generated.h"

class UButton;
class UTextBlock;
class UTitleScreenSubsystem;
class UVerticalBox;

/**
 * The title screen. Used as is, it draws itself: mouse, keyboard or gamepad. Subclass it in a Widget
 * Blueprint to make your own, with the functions of UTitleScreenSubsystem.
 *
 * Texts (Project Settings > Game Texts): TitleScreen.Title, TitleScreen.Continue, TitleScreen.NewGame,
 * TitleScreen.NewGame.Confirm, TitleScreen.NewGame.Warning, TitleScreen.Quit, TitleScreen.Error.
 */
UCLASS(Blueprintable)
class TITLESCREEN_API UTitleScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Where the keyboard and the gamepad start: Continue if there is a save. */
	UWidget* GetFirstFocus() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildScreen();
	UButton* AddButton(UVerticalBox* Column, const FText& Text, TObjectPtr<UTextBlock>& OutLabel);
	UTitleScreenSubsystem* GetTitle() const;

	UFUNCTION()
	void HandleContinue();

	/** The first click only warns when a saved game would be replaced. */
	UFUNCTION()
	void HandleNewGame();

	UFUNCTION()
	void HandleQuit();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> Buttons;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NewGameLabel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Message;

	bool bHasSave = false;
	bool bConfirming = false;
};
