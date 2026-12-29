#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDMissionBridge.generated.h"

/**
 * The running mission: objectives whose turn has come, those done, then the way back. The time left is the
 * one of the dashboard notes, in words: missions have no countdown.
 */
UCLASS()
class PLAYERHUDMISSIONBRIDGE_API UPlayerHUDMissionBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
