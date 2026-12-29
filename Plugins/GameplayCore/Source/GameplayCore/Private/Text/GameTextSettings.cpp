#include "Text/GameTextSettings.h"

#include "GameplayCoreLog.h"
#include "HAL/IConsoleManager.h"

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
