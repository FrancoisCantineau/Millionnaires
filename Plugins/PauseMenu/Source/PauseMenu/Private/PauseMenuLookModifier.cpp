#include "PauseMenuLookModifier.h"

#include "PauseMenuSettings.h"

FInputActionValue UPauseMenuLookModifier::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const UPauseMenuPreferences* Preferences = GetDefault<UPauseMenuPreferences>();
	const double Sensitivity = bStick ? Preferences->StickSensitivity : Preferences->MouseSensitivity;
	const bool bInvert = bStick ? Preferences->bInvertStick : Preferences->bInvertMouse;
	const FVector Value = CurrentValue.Get<FVector>();
	return FInputActionValue(CurrentValue.GetValueType(), FVector(Value.X * Sensitivity, Value.Y * (bInvert ? -Sensitivity : Sensitivity), Value.Z));
}
