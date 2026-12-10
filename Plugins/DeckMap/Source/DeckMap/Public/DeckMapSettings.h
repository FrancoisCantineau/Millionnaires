#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DeckMapSettings.generated.h"

class UDeckMapDefinition;
class UUserWidget;

/** Project Settings > Game > Deck Map. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Deck Map"))
class DECKMAP_API UDeckMapSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDeckMapSettings()
	{
		CategoryName = TEXT("Game");
	}

	/** Map of the Deck Map Screens that have none (the screen class can then be used as is). */
	UPROPERTY(Config, EditAnywhere, Category = "Deck Map")
	TSoftObjectPtr<UDeckMapDefinition> DefaultMap;

	/** Panel added under the texts of those screens (e.g. the quest journal). */
	UPROPERTY(Config, EditAnywhere, Category = "Deck Map")
	TSoftClassPtr<UUserWidget> DefaultSidePanelClass;
};
