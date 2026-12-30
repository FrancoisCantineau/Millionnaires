#include "GamepadLookModifier.h"

#include "GamepadSettings.h"

FVector2D UGamepadLookModifier::GetTurn(const FVector2D& Tilt, float DeltaTime)
{
	const double Size = Tilt.Size();
	if (Size < KINDA_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}
	const UGamepadSettings* Settings = GetDefault<UGamepadSettings>();
	const double Pushed = FMath::Pow(FMath::Min(Size, 1.0), static_cast<double>(Settings->LookCurve));
	const FVector2D Direction = Tilt / Size;
	const double Scale = Pushed * DeltaTime / FMath::Max(Settings->DegreesPerUnit, 0.01f);
	return FVector2D(Direction.X * Settings->YawPerSecond * Scale, Direction.Y * Settings->PitchPerSecond * Scale);
}

FInputActionValue UGamepadLookModifier::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const FVector Value = CurrentValue.Get<FVector>();
	const FVector2D Turn = GetTurn(FVector2D(Value.X, Value.Y), DeltaTime);
	return FInputActionValue(CurrentValue.GetValueType(), FVector(Turn.X, Turn.Y, Value.Z));
}
