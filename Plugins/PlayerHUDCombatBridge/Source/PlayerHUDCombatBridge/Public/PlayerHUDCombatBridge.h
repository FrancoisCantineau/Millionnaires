#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDCombatBridge.generated.h"

/**
 * Health gauge (id Health). It comes up at each hit and each care, says "Wounded" under half and stays
 * on screen once critical. Hits darken the edges of the screen.
 */
UCLASS()
class PLAYERHUDCOMBATBRIDGE_API UPlayerHUDCombatBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;

private:
	TWeakObjectPtr<APawn> LastPawn;
	float LastRatio = 1.f;
};
