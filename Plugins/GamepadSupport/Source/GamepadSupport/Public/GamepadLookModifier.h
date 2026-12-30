#pragma once

#include "CoreMinimal.h"
#include "InputModifiers.h"
#include "GamepadLookModifier.generated.h"

/**
 * Turns the tilt of a stick into a turning speed: finer near the centre, and the same at any frame rate.
 * UGamepadSubsystem adds it to the actions of the settings while the game runs.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Steady Stick Look"))
class GAMEPADSUPPORT_API UGamepadLookModifier : public UInputModifier
{
	GENERATED_BODY()

public:
	/** Look value for one frame. Tilt goes from -1 to 1. */
	static FVector2D GetTurn(const FVector2D& Tilt, float DeltaTime);

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};
