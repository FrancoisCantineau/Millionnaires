#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDStealthBridge.generated.h"

/**
 * Crouched or hidden, two thin gauges: how visible the player is and how much noise they make. A bar for the
 * air left while they hold their breath, and what they can throw while they carry something.
 */
UCLASS()
class PLAYERHUDSTEALTHBRIDGE_API UPlayerHUDStealthBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;

private:
	bool bWasHidden = false;
};
