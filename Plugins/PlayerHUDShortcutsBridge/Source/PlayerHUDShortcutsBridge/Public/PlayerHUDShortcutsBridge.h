#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDShortcutsBridge.generated.h"

/** A bar under the prompt while the player works on a shortcut (lifting a bar, clearing debris). */
UCLASS()
class PLAYERHUDSHORTCUTSBRIDGE_API UPlayerHUDShortcutsBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;
};
