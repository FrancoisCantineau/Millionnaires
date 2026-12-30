#include "STerminalKeyboard.h"

#include "GameFramework/InputSettings.h"
#include "InputCoreTypes.h"

void STerminalKeyboard::Construct(const FArguments& InArgs)
{
	OnKey = InArgs._OnKey;
}

bool STerminalKeyboard::IsPassThrough(const FKey& Key)
{
	if (!Key.IsValid() || Key.IsMouseButton())
	{
		return true;
	}
	if (const UInputSettings* Settings = GetDefault<UInputSettings>())
	{
		if (Settings->ConsoleKeys.Contains(Key))
		{
			return true;
		}
	}
	return Key == EKeys::F1 || Key == EKeys::F2 || Key == EKeys::F3 || Key == EKeys::F4 || Key == EKeys::F5 || Key == EKeys::F6
		|| Key == EKeys::F7 || Key == EKeys::F8 || Key == EKeys::F9 || Key == EKeys::F10 || Key == EKeys::F11 || Key == EKeys::F12;
}

ETerminalKey STerminalKeyboard::Translate(const FKey& Key)
{
	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { return ETerminalKey::Up; }
	if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { return ETerminalKey::Down; }
	if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { return ETerminalKey::Left; }
	if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { return ETerminalKey::Right; }
	if (Key == EKeys::PageUp || Key == EKeys::Gamepad_LeftShoulder) { return ETerminalKey::PageUp; }
	if (Key == EKeys::PageDown || Key == EKeys::Gamepad_RightShoulder) { return ETerminalKey::PageDown; }
	if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom) { return ETerminalKey::Enter; }
	if (Key == EKeys::BackSpace || Key == EKeys::Delete || Key == EKeys::Gamepad_FaceButton_Left) { return ETerminalKey::Erase; }
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right) { return ETerminalKey::Cancel; }
	if (Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Top) { return ETerminalKey::Complete; }
	return ETerminalKey::None;
}

FReply STerminalKeyboard::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (IsPassThrough(Key))
	{
		return FReply::Unhandled();
	}
	const ETerminalKey TerminalKey = Translate(Key);
	if (TerminalKey != ETerminalKey::None)
	{
		OnKey.ExecuteIfBound(TerminalKey, FString());
	}
	// Every other key is kept from the game; the character it types comes through OnKeyChar.
	return FReply::Handled();
}

FReply STerminalKeyboard::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	return IsPassThrough(InKeyEvent.GetKey()) ? FReply::Unhandled() : FReply::Handled();
}

FReply STerminalKeyboard::OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& InCharacterEvent)
{
	const TCHAR Character = InCharacterEvent.GetCharacter();
	if (Character >= 32 && Character != 127)
	{
		OnKey.ExecuteIfBound(ETerminalKey::Char, FString::Chr(Character));
	}
	return FReply::Handled();
}
