#include "GamepadInputProcessor.h"

#include "Framework/Application/SlateApplication.h"
#include "GamepadSettings.h"
#include "GamepadSubsystem.h"
#include "GenericPlatform/GenericWindow.h"
#include "Input/Events.h"

namespace GamepadInputPrivate
{
	/** A stick at rest is never quite at rest. */
	constexpr float WakeTilt = 0.35f;
	constexpr double SamePlace = 2.0;
	const FKey ClickKey = EKeys::Gamepad_FaceButton_Bottom;

	static FPointerEvent MakeMouseEvent(const FSlateApplication& SlateApp, const FVector2D& From, const FVector2D& To, bool bDown, const FKey& Button)
	{
		TSet<FKey> Pressed;
		if (bDown)
		{
			Pressed.Add(EKeys::LeftMouseButton);
		}
		return FPointerEvent(FSlateApplication::CursorPointerIndex, To, From, Pressed, Button, 0.f, SlateApp.GetModifierKeys());
	}
}

FGamepadInputProcessor::FGamepadInputProcessor(UGamepadSubsystem& InOwner)
	: Owner(&InOwner)
{
}

bool FGamepadInputProcessor::WantsPointer() const
{
	const UGamepadSubsystem* Subsystem = Owner.Get();
	return Subsystem && Subsystem->WantsPointer();
}

void FGamepadInputProcessor::Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor)
{
	if (WantsPointer())
	{
		MovePointer(SlateApp, DeltaTime);
	}
	else if (bClicking)
	{
		Click(SlateApp, false); // the screen closed under the finger
	}
	MouseMoved = FMath::Max(0.f, MouseMoved - DeltaTime * GetDefault<UGamepadSettings>()->MouseWakePixels);
}

bool FGamepadInputProcessor::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (UGamepadSubsystem* Subsystem = Owner.Get())
	{
		Subsystem->SetUsingGamepad(Key.IsGamepadKey());
	}
	if (Key != GamepadInputPrivate::ClickKey || !WantsPointer())
	{
		return false;
	}
	if (!bClicking && !InKeyEvent.IsRepeat())
	{
		Click(SlateApp, true);
	}
	return true;
}

bool FGamepadInputProcessor::HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() != GamepadInputPrivate::ClickKey || !bClicking)
	{
		return false;
	}
	Click(SlateApp, false);
	return true;
}

bool FGamepadInputProcessor::HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent)
{
	const FKey Key = InAnalogInputEvent.GetKey();
	const float Tilt = InAnalogInputEvent.GetAnalogValue();
	if (Key == EKeys::Gamepad_LeftX)
	{
		Stick.X = Tilt;
	}
	else if (Key == EKeys::Gamepad_LeftY)
	{
		Stick.Y = Tilt;
	}
	else if (Key != EKeys::Gamepad_RightX && Key != EKeys::Gamepad_RightY)
	{
		return false; // a trigger comes as a button too
	}
	UGamepadSubsystem* Subsystem = Owner.Get();
	if (Subsystem && FMath::Abs(Tilt) > GamepadInputPrivate::WakeTilt)
	{
		Subsystem->SetUsingGamepad(true);
	}
	return false;
}

bool FGamepadInputProcessor::HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	if (bSending || (bPointerMoved && FVector2D::Distance(FVector2D(MouseEvent.GetScreenSpacePosition()), PointerAt) < GamepadInputPrivate::SamePlace))
	{
		return false;
	}
	MouseMoved += static_cast<float>(FVector2D(MouseEvent.GetCursorDelta()).Size());
	UGamepadSubsystem* Subsystem = Owner.Get();
	if (Subsystem && MouseMoved > GetDefault<UGamepadSettings>()->MouseWakePixels)
	{
		MouseMoved = 0.f;
		bPointerMoved = false;
		Subsystem->SetUsingGamepad(false);
	}
	return false;
}

bool FGamepadInputProcessor::HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	UGamepadSubsystem* Subsystem = Owner.Get();
	if (Subsystem && !bSending)
	{
		Subsystem->SetUsingGamepad(false);
	}
	return false;
}

void FGamepadInputProcessor::MovePointer(FSlateApplication& SlateApp, float DeltaTime)
{
	const UGamepadSettings* Settings = GetDefault<UGamepadSettings>();
	const double Tilt = FMath::Min(Stick.Size(), 1.0);
	if (Tilt <= Settings->PointerDeadZone)
	{
		return;
	}
	const double Pushed = FMath::Square((Tilt - Settings->PointerDeadZone) / (1.0 - Settings->PointerDeadZone));
	const FVector2D Direction = Stick.GetSafeNormal();
	const FVector2D From = FVector2D(SlateApp.GetCursorPos());
	// The stick goes up, the screen goes down.
	const FVector2D To = From + FVector2D(Direction.X, -Direction.Y) * Pushed * Settings->PointerSpeed * DeltaTime;

	TGuardValue<bool> Sending(bSending, true);
	SlateApp.SetCursorPos(To);
	// Kept inside the screen or the window by the system.
	PointerAt = FVector2D(SlateApp.GetCursorPos());
	bPointerMoved = true;
	SlateApp.ProcessMouseMoveEvent(GamepadInputPrivate::MakeMouseEvent(SlateApp, From, PointerAt, bClicking, FKey()));
}

void FGamepadInputProcessor::Click(FSlateApplication& SlateApp, bool bDown)
{
	TGuardValue<bool> Sending(bSending, true);
	bClicking = bDown;
	const FVector2D At = FVector2D(SlateApp.GetCursorPos());
	const FPointerEvent Event = GamepadInputPrivate::MakeMouseEvent(SlateApp, At, At, bDown, EKeys::LeftMouseButton);
	if (bDown)
	{
		SlateApp.ProcessMouseButtonDownEvent(TSharedPtr<FGenericWindow>(), Event);
	}
	else
	{
		SlateApp.ProcessMouseButtonUpEvent(Event);
	}
}
