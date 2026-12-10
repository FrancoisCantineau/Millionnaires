#pragma once

#include "CoreMinimal.h"
#include "TerminalTypes.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_TwoParams(FOnTerminalKeyboardKey, ETerminalKey, const FString&);

/**
 * Invisible widget added to the viewport while a terminal is used. It holds the keyboard (and
 * gamepad) focus so typed letters reach the terminal and not the game (no flashlight toggled by
 * typing F), with the real characters of the player's keyboard layout (AZERTY, accents).
 * Mouse events are left to the game (looking around stays possible).
 */
class STerminalKeyboard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STerminalKeyboard) {}
		SLATE_EVENT(FOnTerminalKeyboardKey, OnKey)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& InCharacterEvent) override;

	/** Key of the terminal for a keyboard / gamepad key (None = not used by terminals). */
	static ETerminalKey Translate(const FKey& Key);

private:
	/** Keys left to the game (console). */
	static bool IsPassThrough(const FKey& Key);

	FOnTerminalKeyboardKey OnKey;
};
