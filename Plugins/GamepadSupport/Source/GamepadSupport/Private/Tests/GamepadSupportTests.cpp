#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GamepadLookModifier.h"
#include "GamepadSettings.h"
#include "Input/HeldKeyTrigger.h"
#include "Input/PlayerDevice.h"
#include "Testing/GameTestWorld.h"

/** Two uses for one button: what counts is the held key at the moment the button goes down. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckGamepadHeldKey, "GameCheck.Gamepad.HeldKey", GameTest::Flags)
bool FGameCheckGamepadHeldKey::RunTest(const FString& Parameters)
{
	UHeldKeyTrigger* With = NewObject<UHeldKeyTrigger>();
	With->bWithHeldKey = true;
	UHeldKeyTrigger* Without = NewObject<UHeldKeyTrigger>();
	Without->bWithHeldKey = false;

	TestFalse(TEXT("Alone: not the second use"), With->Evaluate(true, false));
	TestTrue(TEXT("Alone: the first use"), Without->Evaluate(true, false));
	TestFalse(TEXT("Held key pressed after: still not the second use"), With->Evaluate(true, true));
	TestTrue(TEXT("Held key pressed after: the first use goes on"), Without->Evaluate(true, true));
	TestFalse(TEXT("Released"), With->Evaluate(false, true));
	TestFalse(TEXT("Released, first use too"), Without->Evaluate(false, true));
	TestTrue(TEXT("Held key first: the second use"), With->Evaluate(true, true));
	TestFalse(TEXT("Held key first: not the first use"), Without->Evaluate(true, true));
	TestTrue(TEXT("Held key let go: the second use goes on"), With->Evaluate(true, false));
	return true;
}

/** The stick turns the view at the same speed at 30 and at 120 images a second. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckGamepadLook, "GameCheck.Gamepad.Look", GameTest::Flags)
bool FGameCheckGamepadLook::RunTest(const FString& Parameters)
{
	const UGamepadSettings* Settings = GetDefault<UGamepadSettings>();
	const double Slow = 30.0 * UGamepadLookModifier::GetTurn(FVector2D(1.0, 0.0), 1.f / 30.f).X;
	const double Fast = 120.0 * UGamepadLookModifier::GetTurn(FVector2D(1.0, 0.0), 1.f / 120.f).X;
	TestTrue(TEXT("The same turn in one second"), FMath::IsNearlyEqual(Slow, Fast, 0.01));
	TestTrue(TEXT("The speed of the settings"), FMath::IsNearlyEqual(Slow * Settings->DegreesPerUnit, static_cast<double>(Settings->YawPerSecond), 0.1));
	TestTrue(TEXT("Stick at rest"), UGamepadLookModifier::GetTurn(FVector2D::ZeroVector, 0.1f).IsZero());
	TestTrue(TEXT("To the left"), UGamepadLookModifier::GetTurn(FVector2D(-0.5, 0.0), 0.1f).X < 0.0);
	return true;
}

/** Among the keys of an action, the one of the device in hand. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckGamepadKeys, "GameCheck.Gamepad.Keys", GameTest::Flags)
bool FGameCheckGamepadKeys::RunTest(const FString& Parameters)
{
	const TArray<FKey> Keys = { EKeys::E, EKeys::Gamepad_FaceButton_Left };
	TestTrue(TEXT("Keyboard"), PlayerDevice::PickKey(Keys, false) == EKeys::E);
	TestTrue(TEXT("Gamepad"), PlayerDevice::PickKey(Keys, true) == EKeys::Gamepad_FaceButton_Left);
	TestTrue(TEXT("No button: the key all the same"), PlayerDevice::PickKey({ EKeys::E }, true) == EKeys::E);
	TestFalse(TEXT("Nothing mapped"), PlayerDevice::PickKey({}, true).IsValid());

	// Every button of the settings has a picture, and no button has two uses in the same place.
	const UGamepadSettings* Settings = GetDefault<UGamepadSettings>();
	for (const FGamepadButtonMapping& Button : Settings->Buttons)
	{
		int32 Same = 0;
		for (const FGamepadButtonMapping& Other : Settings->Buttons)
		{
			Same += Other.Context == Button.Context && Other.Key == Button.Key && Other.bWithHeldKey == Button.bWithHeldKey ? 1 : 0;
		}
		TestTrue(*FString::Printf(TEXT("%s: one use"), *Button.Key.ToString()), Same == 1);
		TestTrue(*FString::Printf(TEXT("%s: a picture"), *Button.Key.ToString()),
			Settings->Icons.ContainsByPredicate([&Button](const FGamepadKeyIcon& Icon) { return Icon.Key == Button.Key; }));
	}
	return true;
}

#endif
