#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameLocalizationSettings.generated.h"

/** Project Settings > Game > Game Localization. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Localization"))
class GAMELOCALIZATION_API UGameLocalizationSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGameLocalizationSettings();

	/** Relative to the Content folder. One sub-folder per language ("en", "pt-BR"), any number of CSV files in each. Must be in
	 *  "Additional Non-Asset Directories to Package". */
	UPROPERTY(Config, EditAnywhere, Category = "Localization")
	FString Folder = TEXT("Texts");

	/** Language the game is written in. */
	UPROPERTY(Config, EditAnywhere, Category = "Localization")
	FString NativeCulture = TEXT("en");

	/** Language of the few texts that are translated into the native one (widgets, engine plugins). */
	UPROPERTY(Config, EditAnywhere, Category = "Localization")
	FString OtherSourceCulture = TEXT("en");
};
