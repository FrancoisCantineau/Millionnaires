#include "IconSubsystem.h"

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "Engine/Texture2D.h"
#include "Input/PlayerDevice.h"

UTexture2D* UIconSubsystem::GetIconForAction(const UInputAction* Action) const
{
	if (!Action) return nullptr;

	UWorld* World = GetWorld();
	if (!World) return nullptr;

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC) return nullptr;

	ULocalPlayer* LP = PC->GetLocalPlayer();
	if (!LP) return nullptr;

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP);

	if (!Subsystem) return nullptr;

	TArray<FKey> Keys = Subsystem->QueryKeysMappedToAction(Action);

	const FKey Key = PlayerDevice::PickKey(Keys, PlayerDevice::IsUsingGamepad());
	if (UTexture2D* Button = PlayerDevice::GetKeyIcon(Key))
	{
		return Button;
	}
	return IconSet && Key.IsValid() ? IconSet->GetIconForKey(Key) : nullptr;
}
