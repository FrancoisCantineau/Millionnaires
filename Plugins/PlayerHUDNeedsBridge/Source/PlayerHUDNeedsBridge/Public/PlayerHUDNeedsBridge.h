#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDNeedsBridge.generated.h"

/**
 * One gauge per Need component of the pawn; its id is the end of the need tag (Need.Hunger -> Hunger).
 * It comes up when the player eats, at each stage and every tenth lost, and stays once nearly empty.
 */
UCLASS()
class PLAYERHUDNEEDSBRIDGE_API UPlayerHUDNeedsBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
