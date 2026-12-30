#include "Input/PlayerDevice.h"

#include "UObject/WeakObjectPtr.h"

namespace PlayerDevice
{
	static IPlayerDeviceProvider* CurrentProvider = nullptr;
	static TArray<TWeakObjectPtr<const UObject>> ScreensReadingGamepad;

	void SetProvider(IPlayerDeviceProvider* Provider)
	{
		CurrentProvider = Provider;
		OnChanged().Broadcast();
	}

	void ClearProvider(const IPlayerDeviceProvider* Provider)
	{
		if (CurrentProvider == Provider)
		{
			CurrentProvider = nullptr;
			OnChanged().Broadcast();
		}
	}

	bool HasProvider()
	{
		return CurrentProvider != nullptr;
	}

	bool IsUsingGamepad()
	{
		return CurrentProvider && CurrentProvider->IsUsingGamepad();
	}

	bool WantsPressOnce()
	{
		return CurrentProvider && CurrentProvider->WantsPressOnce();
	}

	FSimpleMulticastDelegate& OnChanged()
	{
		static FSimpleMulticastDelegate Delegate;
		return Delegate;
	}

	FText GetKeyName(const FKey& Key, const FKey& HeldKey)
	{
		if (!Key.IsValid())
		{
			return FText::GetEmpty();
		}
		FText Name = CurrentProvider ? CurrentProvider->GetKeyName(Key) : FText::GetEmpty();
		if (Name.IsEmpty())
		{
			Name = Key.GetDisplayName(/*bLongDisplayName*/ false);
		}
		return HeldKey.IsValid()
			? FText::FromString(FString::Printf(TEXT("%s + %s"), *GetKeyName(HeldKey).ToString(), *Name.ToString()))
			: Name;
	}

	UTexture2D* GetKeyIcon(const FKey& Key)
	{
		return CurrentProvider && Key.IsValid() ? CurrentProvider->GetKeyIcon(Key) : nullptr;
	}

	FKey PickKey(const TArray<FKey>& Keys, bool bGamepad)
	{
		const FKey* Best = Keys.FindByPredicate([bGamepad](const FKey& Key) { return Key.IsGamepadKey() == bGamepad; });
		return Best ? *Best : (Keys.Num() > 0 ? Keys[0] : FKey());
	}

	FText GetActionKeyName(const UInputAction* Action, const TArray<FKey>& Keys, bool bGamepad, FKey* OutKey)
	{
		const FKey Key = PickKey(Keys, bGamepad);
		const FKey HeldKey = CurrentProvider && Key.IsGamepadKey() ? CurrentProvider->GetHeldKey(Action, Key) : FKey();
		if (OutKey)
		{
			*OutKey = HeldKey.IsValid() ? FKey() : Key;
		}
		return GetKeyName(Key, HeldKey);
	}

	void SetScreenReadsGamepad(const UObject* Owner, bool bReads)
	{
		ScreensReadingGamepad.RemoveAll([Owner](const TWeakObjectPtr<const UObject>& Other) { return !Other.IsValid() || Other.Get() == Owner; });
		if (bReads && Owner)
		{
			ScreensReadingGamepad.Add(Owner);
		}
	}

	bool DoesScreenReadGamepad()
	{
		return ScreensReadingGamepad.ContainsByPredicate([](const TWeakObjectPtr<const UObject>& Other) { return Other.IsValid(); });
	}
}
