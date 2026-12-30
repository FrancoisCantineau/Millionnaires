#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ShortcutSettings.generated.h"

class UShortcutNetworkDefinition;

/** Project Settings > Game > Shortcuts. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shortcuts"))
class SHIPSHORTCUTS_API UShortcutSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** The shortcuts of the game. Empty = they still open and are saved, but have no name, no length and no place on the maps. */
	UPROPERTY(Config, EditAnywhere, Category = "Shortcuts")
	TSoftObjectPtr<UShortcutNetworkDefinition> Network;
};
