#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDFlashlightBridge.generated.h"

/**
 * Battery of the flashlight (id Flashlight). It comes up when the lamp is switched, recharged and every
 * quarter lost, and stays while the lamp is on and nearly empty.
 */
UCLASS()
class PLAYERHUDFLASHLIGHTBRIDGE_API UPlayerHUDFlashlightBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
