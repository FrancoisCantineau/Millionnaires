#include "Input/HeldKeyTrigger.h"

#include "EnhancedPlayerInput.h"

bool UHeldKeyTrigger::Evaluate(bool bPressed, bool bHeldKeyDown)
{
	if (bPressed && !bDown)
	{
		bCounts = bHeldKeyDown == bWithHeldKey;
	}
	bDown = bPressed;
	return bDown && bCounts;
}

ETriggerState UHeldKeyTrigger::UpdateState_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue ModifiedValue, float DeltaTime)
{
	const bool bHeldKeyDown = PlayerInput && HeldKey.IsValid() && PlayerInput->IsPressed(HeldKey);
	return Evaluate(IsActuated(ModifiedValue), bHeldKeyDown) ? ETriggerState::Triggered : ETriggerState::None;
}
