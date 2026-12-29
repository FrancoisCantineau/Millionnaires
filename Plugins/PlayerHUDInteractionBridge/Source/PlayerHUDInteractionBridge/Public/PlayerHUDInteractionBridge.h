#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDInteractionBridge.generated.h"

class UInputAction;

/** The prompt of the Interaction component, drawn by the HUD. The component stops drawing its own. */
UCLASS()
class PLAYERHUDINTERACTIONBRIDGE_API UPlayerHUDInteractionBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

protected:
	virtual void GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;

	bool bActionLoaded = false;
};
