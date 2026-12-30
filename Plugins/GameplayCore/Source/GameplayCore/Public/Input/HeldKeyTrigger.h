#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "InputTriggers.h"
#include "HeldKeyTrigger.generated.h"

/**
 * Two uses for one button: the mapping counts only if another key was held (or was not) when the button went down.
 * What was started goes on until the button is released, whatever becomes of the other key.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "With / Without Held Key"))
class GAMEPLAYCORE_API UHeldKeyTrigger : public UInputTrigger
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger Settings")
	FKey HeldKey;

	/** True: only with Held Key. False: only without it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger Settings")
	bool bWithHeldKey = true;

	/** One reading of the button. */
	bool Evaluate(bool bPressed, bool bHeldKeyDown);

protected:
	virtual ETriggerState UpdateState_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue ModifiedValue, float DeltaTime) override;

private:
	bool bDown = false;
	bool bCounts = false;
};
