#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDDialogueBridge.generated.h"

/** The last radio messages (UCommsSubsystem), shown with the check key of the HUD. */
UCLASS()
class PLAYERHUDDIALOGUEBRIDGE_API UPlayerHUDDialogueBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
