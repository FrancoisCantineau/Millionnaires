#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameTextSettings.generated.h"

/** One text replaced by the game: Key is the one the plugin documents (README), Text the game's wording. */
USTRUCT(BlueprintType)
struct GAMEPLAYCORE_API FGameTextOverride
{
	GENERATED_BODY()

	/** Key documented by the plugin, e.g. "Loot.Prompt.Search". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FName Key;

	/** Replacement. Format arguments ({0}, {1}...) must match the plugin's default text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText Text;
};

/**
 * Project Settings > Game > Game Texts.
 *
 * Reusable plugins write their player-facing texts in English (localizable LOCTEXT) and look each
 * one up here first through GameText::Get(Key, Default). A game changes the wording, or writes
 * it directly in its own language without a localization pass, by adding overrides in
 * DefaultGame.ini:
 *
 *   [/Script/GameplayCore.GameTextSettings]
 *   +Overrides=(Key="Loot.Prompt.Search",Text=NSLOCTEXT("MyGame","Loot.Prompt.Search","Fouiller {0}"))
 *
 * Every plugin README lists its keys. Console: text.list prints the overrides.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Texts"))
class GAMEPLAYCORE_API UGameTextSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGameTextSettings();

	UPROPERTY(Config, EditAnywhere, Category = "Texts", meta = (TitleProperty = "Key"))
	TArray<FGameTextOverride> Overrides;

	/** The override for Key, or null. */
	const FText* Find(FName Key) const;
};

namespace GameText
{
	/** The game's override for Key (Project Settings > Game Texts), else Default. */
	GAMEPLAYCORE_API FText Get(FName Key, const FText& Default);

	/**
	 * Every non-empty override whose key starts with KeyPrefix, in the order of the settings
	 * (lists such as "Shop.IdleLine.1", "Shop.IdleLine.2"...). Empty if the game sets none.
	 */
	GAMEPLAYCORE_API TArray<FText> GetAll(const FString& KeyPrefix);

	/** False: the overrides are ignored, the plugins speak English (a language option, for a game that writes
	 *  its overrides in another language). On by default. */
	GAMEPLAYCORE_API void UseOverrides(bool bUse);
}
