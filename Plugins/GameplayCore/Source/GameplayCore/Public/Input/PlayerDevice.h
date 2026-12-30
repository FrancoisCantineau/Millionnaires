#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UInputAction;
class UTexture2D;

/** Answers for the namespace below. One at a time: the plugin that looks after the gamepad. */
class IPlayerDeviceProvider
{
public:
	virtual ~IPlayerDeviceProvider() = default;

	virtual bool IsUsingGamepad() const = 0;
	/** Empty: the engine's own name is used. */
	virtual FText GetKeyName(const FKey& Key) const = 0;
	/** May be null. */
	virtual UTexture2D* GetKeyIcon(const FKey& Key) const = 0;
	/** The button to hold for Key to do Action. Invalid: none. */
	virtual FKey GetHeldKey(const UInputAction* Action, const FKey& Key) const = 0;
	/** With this device in hand, running and crouching start and stop with one press each. */
	virtual bool WantsPressOnce() const = 0;
};

/**
 * What the player holds, keyboard and mouse or gamepad, and what its keys are called: for every plugin that writes
 * a key on screen. Without a provider: keyboard and mouse, and the engine's names.
 */
namespace PlayerDevice
{
	/** Replaces the provider there was. Call ClearProvider before it is destroyed. */
	GAMEPLAYCORE_API void SetProvider(IPlayerDeviceProvider* Provider);
	GAMEPLAYCORE_API void ClearProvider(const IPlayerDeviceProvider* Provider);
	GAMEPLAYCORE_API bool HasProvider();

	GAMEPLAYCORE_API bool IsUsingGamepad();
	GAMEPLAYCORE_API bool WantsPressOnce();
	/** The other device, or its buttons have other names. For providers to call. */
	GAMEPLAYCORE_API FSimpleMulticastDelegate& OnChanged();

	/** Short name ("E", "LB", "LB + Y" when HeldKey is valid). */
	GAMEPLAYCORE_API FText GetKeyName(const FKey& Key, const FKey& HeldKey = FKey());
	GAMEPLAYCORE_API UTexture2D* GetKeyIcon(const FKey& Key);

	/** The key of the device in hand, or the first one. Invalid if Keys is empty. */
	GAMEPLAYCORE_API FKey PickKey(const TArray<FKey>& Keys, bool bGamepad);
	/** Name of the key of Action to show, among those mapped to it. OutKey: that key, when it is pressed alone. */
	GAMEPLAYCORE_API FText GetActionKeyName(const UInputAction* Action, const TArray<FKey>& Keys, bool bGamepad, FKey* OutKey = nullptr);

	/** A screen that reads the gamepad by itself: no pointer moved with the stick over it. Forgotten if Owner is destroyed. */
	GAMEPLAYCORE_API void SetScreenReadsGamepad(const UObject* Owner, bool bReads);
	GAMEPLAYCORE_API bool DoesScreenReadGamepad();
}
