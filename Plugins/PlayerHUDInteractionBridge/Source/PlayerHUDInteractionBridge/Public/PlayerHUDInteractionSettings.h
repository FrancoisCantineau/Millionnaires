#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PlayerHUDInteractionSettings.generated.h"

class UInputAction;

/** Project Settings > Game > Player HUD Interaction. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Player HUD Interaction"))
class PLAYERHUDINTERACTIONBRIDGE_API UPlayerHUDInteractionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Its key is shown next to the prompt. Empty = no key. */
	UPROPERTY(Config, EditAnywhere, Category = "HUD")
	TSoftObjectPtr<UInputAction> InteractAction;
};
