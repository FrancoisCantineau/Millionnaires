#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDWeaponsBridge.generated.h"

/**
 * The weapon in the hands of the Weapons Manager: name, rounds in it and in the bag, wear in words and
 * as a thin bar. Jammed, broken and empty stay on screen.
 */
UCLASS()
class PLAYERHUDWEAPONSBRIDGE_API UPlayerHUDWeaponsBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;

private:
	double LastCheckTime = 0.0;
};
