#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Pages of the built-in options. A bridge can add rows to them, or its own page. */
namespace PauseMenuPage
{
	extern PAUSEMENU_API const FName Main;
	extern PAUSEMENU_API const FName Options;
	/** Filled by a bridge only. */
	extern PAUSEMENU_API const FName Accessibility;
	extern PAUSEMENU_API const FName Controls;
	extern PAUSEMENU_API const FName Keys;
	extern PAUSEMENU_API const FName Display;
	extern PAUSEMENU_API const FName Quality;
	extern PAUSEMENU_API const FName Sound;
	extern PAUSEMENU_API const FName Interface;
	extern PAUSEMENU_API const FName Language;
	extern PAUSEMENU_API const FName Load;
	extern PAUSEMENU_API const FName Quit;
	extern PAUSEMENU_API const FName KeepVideo;
}

enum class EPauseMenuRow : uint8
{
	/** A title between rows. Cannot be selected. */
	Heading,
	/** Runs something, or opens a page. */
	Action,
	Toggle,
	Slider,
	Choice,
	/** A key the player can change. */
	Key
};

/** One line of the menu: what it says, and how to read and change its value. */
struct PAUSEMENU_API FPauseMenuRow
{
	EPauseMenuRow Kind = EPauseMenuRow::Action;
	FName Id;
	/** Page it belongs to. */
	FName Page;
	FText Label;
	/** One sentence at the bottom of the menu while the row is selected. */
	FText Help;
	bool bEnabled = true;

	// ---- Toggle (0 or 1), Slider, Choice (index, -1 = none of them) ----
	TFunction<float()> Get;
	TFunction<void(float)> Set;
	/** Back to the game's own value (the last row of the page). */
	TFunction<void()> Reset;

	float Min = 0.f;
	float Max = 1.f;
	float Step = 0.05f;
	/** Text of a slider value. Unset: percent. */
	TFunction<FText(float)> Format;

	TArray<FText> Choices;

	// ---- Action ----
	TFunction<void()> Run;
	/** Page opened after Run. */
	FName OpensPage;
	/** Leaves the current page after Run. */
	bool bGoesBack = false;

	// ---- Key ----
	TFunction<FKey()> GetKey;
	/** Returns what there is to tell the player (a key swapped with another action), or nothing. */
	TFunction<FText(const FKey&)> SetKey;
	bool bGamepadKey = false;
	/** Shown with the key: the button to hold with it. */
	FKey HeldKey;
};

struct FPauseMenuPageInfo
{
	FName Id;
	FText Label;
	int32 Order = 0;
};

/** Filled by everyone who has options to offer, each time the menu shows a page. */
class PAUSEMENU_API FPauseMenuRows
{
public:
	/** Declares a page of the options. Adding rows to a page nobody declared hides them. Twice is harmless. */
	void AddPage(FName Id, const FText& Label, int32 Order);

	/** The returned row stays valid until the next Add. */
	FPauseMenuRow& AddHeading(FName Page, const FText& Label);
	FPauseMenuRow& AddAction(FName Page, FName Id, const FText& Label, TFunction<void()> Run);
	FPauseMenuRow& AddToggle(FName Page, FName Id, const FText& Label, TFunction<bool()> Get, TFunction<void(bool)> Set, bool bDefault);
	FPauseMenuRow& AddSlider(FName Page, FName Id, const FText& Label, float Min, float Max, float Step,
		TFunction<float()> Get, TFunction<void(float)> Set, float Default);
	FPauseMenuRow& AddChoice(FName Page, FName Id, const FText& Label, const TArray<FText>& Choices,
		TFunction<int32()> Get, TFunction<void(int32)> Set, int32 Default);
	FPauseMenuRow& AddKey(FName Page, FName Id, const FText& Label, bool bGamepad,
		TFunction<FKey()> Get, TFunction<FText(const FKey&)> Set);

	TArray<FPauseMenuPageInfo> Pages;
	TArray<FPauseMenuRow> Rows;

private:
	FPauseMenuRow& Add(EPauseMenuRow Kind, FName Page, FName Id, const FText& Label);
};

/** What the widget draws. */
struct FPauseMenuPageContent
{
	FText Title;
	/** Under the title. */
	FText Text;
	TArray<FPauseMenuRow> Rows;
};
