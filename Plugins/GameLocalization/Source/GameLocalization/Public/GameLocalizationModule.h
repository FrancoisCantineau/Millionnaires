#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * Reads Content/<Folder>/<culture>/*.csv and hands the translations to the engine, which then shows every FText with the same
 * namespace and key in the language of the player. Who chooses the language does not matter (SetCurrentLanguageAndLocale).
 */
class GAMELOCALIZATION_API FGameLocalizationModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;

	/** Reads the files again (console: loc.reload). Returns the number of translations. */
	int32 LoadTranslations();

	/** Translations of each language found. */
	const TMap<FString, int32>& GetCounts() const { return Counts; }

private:
	TMap<FString, int32> Counts;
};
