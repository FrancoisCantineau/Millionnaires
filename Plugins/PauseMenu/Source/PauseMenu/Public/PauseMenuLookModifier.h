#pragma once

#include "CoreMinimal.h"
#include "InputModifiers.h"
#include "PauseMenuLookModifier.generated.h"

/**
 * Applies the sensitivity and the inversion chosen by the player to a look action. UPauseMenuOptions
 * adds it to the actions listed in the settings while the game runs: no asset to edit.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Player Look Options"))
class PAUSEMENU_API UPauseMenuLookModifier : public UInputModifier
{
	GENERATED_BODY()

public:
	/** Which of the player's two sets of choices. */
	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bStick = false;

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};
