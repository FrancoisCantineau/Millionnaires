#include "GameLocalizationModule.h"

#include "GameLocalizationSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/PolyglotTextData.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

DEFINE_LOG_CATEGORY_STATIC(LogGameLocalization, Log, All);

IMPLEMENT_MODULE(FGameLocalizationModule, GameLocalization)

UGameLocalizationSettings::UGameLocalizationSettings()
{
	CategoryName = TEXT("Game");
}

namespace GameLocalizationPrivate
{
	/** One text and its translations: the engine takes all the languages of a text at once. */
	struct FEntry
	{
		FString Namespace;
		FString Key;
		FString Source;
		FString SourceCulture;
		TMap<FString, FString> Translations;
	};

	/** Columns Namespace, Key, Source, Translation, in any order. Line breaks are written \n, as in a string table. */
	int32 ReadFile(const FString& Path, const FString& Culture, const FString& SourceCulture, TMap<FString, FEntry>& Out)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogGameLocalization, Error, TEXT("Cannot read %s"), *Path);
			return 0;
		}
		const FCsvParser Parser(MoveTemp(Text));
		const FCsvParser::FRows& Rows = Parser.GetRows();
		int32 NamespaceColumn = INDEX_NONE, KeyColumn = INDEX_NONE, SourceColumn = INDEX_NONE, TranslationColumn = INDEX_NONE;
		if (Rows.Num() > 0)
		{
			for (int32 Column = 0; Column < Rows[0].Num(); ++Column)
			{
				const FString Name(Rows[0][Column]);
				NamespaceColumn = Name == TEXT("Namespace") ? Column : NamespaceColumn;
				KeyColumn = Name == TEXT("Key") ? Column : KeyColumn;
				SourceColumn = Name == TEXT("Source") ? Column : SourceColumn;
				TranslationColumn = Name == TEXT("Translation") ? Column : TranslationColumn;
			}
		}
		const int32 Last = FMath::Max(FMath::Max(NamespaceColumn, KeyColumn), FMath::Max(SourceColumn, TranslationColumn));
		if (NamespaceColumn == INDEX_NONE || KeyColumn == INDEX_NONE || SourceColumn == INDEX_NONE || TranslationColumn == INDEX_NONE)
		{
			UE_LOG(LogGameLocalization, Error, TEXT("%s: the first line must name the columns Namespace, Key, Source and Translation."), *Path);
			return 0;
		}

		int32 Count = 0;
		for (int32 Index = 1; Index < Rows.Num(); ++Index)
		{
			if (Rows[Index].Num() <= Last)
			{
				continue;
			}
			const FString Key(Rows[Index][KeyColumn]);
			const FString Source = FString(Rows[Index][SourceColumn]).ReplaceEscapedCharWithChar();
			const FString Translation = FString(Rows[Index][TranslationColumn]).ReplaceEscapedCharWithChar();
			if (Key.IsEmpty() || Source.IsEmpty() || Translation.IsEmpty())
			{
				continue;    // not translated yet: the text stays as it was written
			}
			const FString Namespace(Rows[Index][NamespaceColumn]);
			FEntry& Entry = Out.FindOrAdd(Namespace + TEXT("\n") + Key);
			if (Entry.Key.IsEmpty())
			{
				Entry.Namespace = Namespace;
				Entry.Key = Key;
				Entry.Source = Source;
				Entry.SourceCulture = SourceCulture;
			}
			else if (!Entry.Source.Equals(Source, ESearchCase::CaseSensitive))
			{
				UE_LOG(LogGameLocalization, Warning, TEXT("%s: %s was translated from other words than in another language, ignored."), *Path, *Key);
				continue;
			}
			Entry.Translations.Add(Culture, Translation);
			++Count;
		}
		return Count;
	}
}

void FGameLocalizationModule::StartupModule()
{
	LoadTranslations();
}

int32 FGameLocalizationModule::LoadTranslations()
{
	using namespace GameLocalizationPrivate;

	const UGameLocalizationSettings* Settings = GetDefault<UGameLocalizationSettings>();
	const FString Root = FPaths::Combine(FPaths::ProjectContentDir(), Settings->Folder);
	Counts.Reset();

	TMap<FString, FEntry> Entries;
	TArray<FString> Cultures;
	IFileManager::Get().FindFiles(Cultures, *FPaths::Combine(Root, TEXT("*")), false, true);
	Cultures.Sort();
	for (const FString& Culture : Cultures)
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *FPaths::Combine(Root, Culture, TEXT("*.csv")), true, false);
		Files.Sort();
		const FString& SourceCulture = Culture == Settings->NativeCulture ? Settings->OtherSourceCulture : Settings->NativeCulture;
		for (const FString& File : Files)
		{
			Counts.FindOrAdd(Culture) += ReadFile(FPaths::Combine(Root, Culture, File), Culture, SourceCulture, Entries);
		}
	}

	TArray<FPolyglotTextData> Data;
	Data.Reserve(Entries.Num());
	for (const TPair<FString, FEntry>& Pair : Entries)
	{
		const FEntry& Entry = Pair.Value;
		FPolyglotTextData& Text = Data.Emplace_GetRef(ELocalizedTextSourceCategory::Game, Entry.Namespace, Entry.Key, Entry.Source, Entry.SourceCulture);
		for (const TPair<FString, FString>& Translation : Entry.Translations)
		{
			Text.AddLocalizedString(Translation.Key, Translation.Value);
		}
		// A language without this text: leave it to the localization files of the project, if any.
		Text.IsMinimalPatch(true);
	}
	if (Data.Num() > 0)
	{
		FTextLocalizationManager::Get().RegisterPolyglotTextData(TArrayView<const FPolyglotTextData>(Data), true);
	}

	int32 Total = 0;
	for (const TPair<FString, int32>& Pair : Counts)
	{
		Total += Pair.Value;
		UE_LOG(LogGameLocalization, Log, TEXT("%s: %d translation(s)"), *Pair.Key, Pair.Value);
	}
	if (Total == 0)
	{
		UE_LOG(LogGameLocalization, Warning, TEXT("No translation in %s. In a packaged game, add this folder to the non-asset directories to package."), *Root);
	}
	return Total;
}

static FAutoConsoleCommand GGameLocalizationReloadCommand(
	TEXT("loc.reload"),
	TEXT("Reads the translation files again."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const int32 Total = FModuleManager::LoadModuleChecked<FGameLocalizationModule>(TEXT("GameLocalization")).LoadTranslations();
		UE_LOG(LogGameLocalization, Display, TEXT("%d translation(s) read."), Total);
	}));

static FAutoConsoleCommand GGameLocalizationStatusCommand(
	TEXT("loc.status"),
	TEXT("Current language and number of translations of each language."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		UE_LOG(LogGameLocalization, Display, TEXT("Language: %s. Game written in: %s."), *FInternationalization::Get().GetCurrentLanguage()->GetName(),
			*GetDefault<UGameLocalizationSettings>()->NativeCulture);
		for (const TPair<FString, int32>& Pair : FModuleManager::LoadModuleChecked<FGameLocalizationModule>(TEXT("GameLocalization")).GetCounts())
		{
			UE_LOG(LogGameLocalization, Display, TEXT("  %s: %d translation(s)"), *Pair.Key, Pair.Value);
		}
	}));
