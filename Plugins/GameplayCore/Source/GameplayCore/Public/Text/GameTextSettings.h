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

/** The words of the game's own content, in one CSV file. */
USTRUCT(BlueprintType)
struct GAMEPLAYCORE_API FGameTextTable
{
	GENERATED_BODY()

	/** Name of the string table, also the namespace of its texts for a translation. Assets are linked to it: do not rename. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FName Id;

	/** CSV with the columns Key and SourceString, relative to the Content folder. Its folder must be in "Additional
	 *  Non-Asset Directories to Package". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FString File;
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
 * The words of the content itself (items, missions, dialogues) go in a table: a CSV file registered
 * at startup as a string table, that assets are linked to. A game without content texts sets none.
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

	/** Registered when the game starts. In the editor, a saved CSV file is read again by itself. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts", meta = (TitleProperty = "Id", ConfigRestartRequired = true))
	TArray<FGameTextTable> Tables;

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

	/** Words read from a file (an imported plan...) as a translatable text: linked to the table that holds them, else a plain
	 *  text. The key of the words in the table must be KeyOf(Words). */
	GAMEPLAYCORE_API FText FromTables(const FString& Words);

	/** Key of a text in a table filled by a tool: the first 12 characters of the SHA-1 of its words in UTF-8. */
	GAMEPLAYCORE_API FString KeyOf(const FString& Words);

	/** Reads the tables of the settings. Called by the module at startup. */
	void RegisterTables();
	void UnregisterTables();

	/** False: the overrides are ignored, the plugins speak English (a language option, for a game that writes
	 *  its overrides in another language). On by default. */
	GAMEPLAYCORE_API void UseOverrides(bool bUse);
}
