#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDRepairBridge.generated.h"

/** A bar under the prompt while the player works on a repair point, or while a point of a hold group holds. */
UCLASS()
class PLAYERHUDREPAIRBRIDGE_API UPlayerHUDRepairBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
