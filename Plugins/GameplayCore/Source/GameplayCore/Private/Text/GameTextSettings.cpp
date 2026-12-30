#include "Text/GameTextSettings.h"

#include "GameplayCoreLog.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

UGameTextSettings::UGameTextSettings()
{
	CategoryName = TEXT("Game");
}

const FText* UGameTextSettings::Find(FName Key) const
{
	if (Key.IsNone())
	{
		return nullptr;
	}
	// A few dozen entries at most: a linear search is cheaper than keeping a map in sync with the editor.
	for (const FGameTextOverride& Override : Overrides)
	{
		if (Override.Key == Key)
		{
			return &Override.Text;
		}
	}
	return nullptr;
}

static bool GUseGameTextOverrides = true;

void GameText::UseOverrides(bool bUse)
{
	GUseGameTextOverrides = bUse;
}

FText GameText::Get(FName Key, const FText& Default)
{
	const UGameTextSettings* Settings = GetDefault<UGameTextSettings>();
	const FText* Found = Settings && GUseGameTextOverrides ? Settings->Find(Key) : nullptr;
	return (Found && !Found->IsEmpty()) ? *Found : Default;
}

TArray<FText> GameText::GetAll(const FString& KeyPrefix)
{
	TArray<FText> Result;
	if (!GUseGameTextOverrides)
	{
		return Result;
	}
	for (const FGameTextOverride& Override : GetDefault<UGameTextSettings>()->Overrides)
	{
		if (!Override.Text.IsEmpty() && Override.Key.ToString().StartsWith(KeyPrefix))
		{
			Result.Add(Override.Text);
		}
	}
	return Result;
}

FString GameText::KeyOf(const FString& Words)
{
	const FTCHARToUTF8 Utf8(*Words);
	return FSHA1::HashBuffer(Utf8.Get(), Utf8.Length()).ToString().Left(12).ToLower();
}

FText GameText::FromTables(const FString& Words)
{
	if (!Words.IsEmpty())
	{
		const FString Key = KeyOf(Words);
		for (const FGameTextTable& Table : GetDefault<UGameTextSettings>()->Tables)
		{
			const FStringTableConstPtr Found = FStringTableRegistry::Get().FindStringTable(Table.Id);
			if (Found.IsValid() && Found->FindEntry(Key).IsValid())
			{
				return FText::FromStringTable(Table.Id, Key);
			}
		}
	}
	return FText::FromString(Words);
}

void GameText::RegisterTables()
{
	for (const FGameTextTable& Table : GetDefault<UGameTextSettings>()->Tables)
	{
		if (Table.Id.IsNone() || Table.File.IsEmpty())
		{
			continue;
		}
		if (!FPaths::FileExists(FPaths::Combine(FPaths::ProjectContentDir(), Table.File)))
		{
			UE_LOG(LogGameplayCore, Error, TEXT("Text table '%s': Content/%s is missing, its texts cannot be shown. In a packaged game, add its folder to the non-asset directories to package."),
				*Table.Id.ToString(), *Table.File);
			continue;
		}
		// What LOCTABLE_FROMFILE_GAME does, with names that come from the settings.
		FStringTableRegistry::Get().Internal_LocTableFromFile(Table.Id, Table.Id.ToString(), Table.File, FPaths::ProjectContentDir());
	}
}

void GameText::UnregisterTables()
{
	if (UObjectInitialized())
	{
		for (const FGameTextTable& Table : GetDefault<UGameTextSettings>()->Tables)
		{
			FStringTableRegistry::Get().UnregisterStringTable(Table.Id);
		}
	}
}

static FAutoConsoleCommand GGameTextListCommand(
	TEXT("text.list"),
	TEXT("Prints the game text overrides (Project Settings > Game Texts)."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const UGameTextSettings* Settings = GetDefault<UGameTextSettings>();
		UE_LOG(LogGameplayCore, Display, TEXT("%d game text override(s):"), Settings->Overrides.Num());
		for (const FGameTextOverride& Override : Settings->Overrides)
		{
			UE_LOG(LogGameplayCore, Display, TEXT("  %s = %s"), *Override.Key.ToString(), *Override.Text.ToString());
		}
	}));
