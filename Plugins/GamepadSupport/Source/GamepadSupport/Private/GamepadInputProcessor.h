#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "UObject/WeakObjectPtr.h"

class UGamepadSubsystem;

/** Sees every key before the game does: tells which device is in hand, and drives the pointer. */
class FGamepadInputProcessor : public IInputProcessor
{
public:
	explicit FGamepadInputProcessor(UGamepadSubsystem& InOwner);

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual const TCHAR* GetDebugName() const override { return TEXT("GamepadSupport"); }

private:
	bool WantsPointer() const;
	void MovePointer(FSlateApplication& SlateApp, float DeltaTime);
	void Click(FSlateApplication& SlateApp, bool bDown);

	TWeakObjectPtr<UGamepadSubsystem> Owner;
	FVector2D Stick = FVector2D::ZeroVector;
	/** Where the stick put the cursor: the move the system reports for it is not the player's hand on the mouse. */
	FVector2D PointerAt = FVector2D::ZeroVector;
	float MouseMoved = 0.f;
	bool bPointerMoved = false;
	bool bClicking = false;
	/** Our own events come back through here. */
	bool bSending = false;
};
