#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "TerminalTypes.generated.h"

class AActor;
class UTexture;
class UTerminalStep;

/** Phosphor colour of a terminal screen. */
UENUM(BlueprintType)
enum class ETerminalPalette : uint8
{
	/** Warm amber phosphor (P3). */
	Amber,
	/** Green phosphor (P1). */
	Green,
	/** Cold white-blue phosphor (P4). */
	White,
	/** The Custom colours of the theme. */
	Custom
};

/** Look and feel of a terminal screen. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalTheme
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	ETerminalPalette Palette = ETerminalPalette::Amber;

	/** Text colour when Palette is Custom. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme", meta = (EditCondition = "Palette == ETerminalPalette::Custom"))
	FLinearColor CustomPhosphor = FLinearColor(1.f, 0.62f, 0.16f, 1.f);

	/** Screen colour when Palette is Custom (a CRT is never fully black). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme", meta = (EditCondition = "Palette == ETerminalPalette::Custom"))
	FLinearColor CustomBackground = FLinearColor(0.018f, 0.010f, 0.004f, 1.f);

	/** Characters per line. Text is wrapped to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme", meta = (ClampMin = "20", ClampMax = "160"))
	int32 Columns = 60;

	/** Lines on screen, header and footer included. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme", meta = (ClampMin = "8", ClampMax = "80"))
	int32 Rows = 22;

	/** How fast new text is typed out. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme", meta = (ClampMin = "0.0"))
	float CharsPerSecond = 900.f;

	/** Everything in capitals, like the old systems. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	bool bUppercase = true;

	/** Dark horizontal lines. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme|CRT", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Scanlines = 0.35f;

	/** Halo around the letters. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme|CRT", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Glow = 0.45f;

	/** Brightness wobble of the tube. 0 = steady. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme|CRT", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Flicker = 0.06f;

	/** Dark corners. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme|CRT", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Vignette = 0.55f;

	/** Bright band slowly rolling down the screen. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme|CRT", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RollingBand = 0.35f;

	/** Static on the screen even with a perfect signal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme|CRT", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Noise = 0.04f;

	/** Empty border around the text, in fractions of the screen size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme", meta = (ClampMin = "0.0", ClampMax = "0.3"))
	FVector2D Margin = FVector2D(0.05f, 0.06f);

	FLinearColor GetPhosphor() const;
	FLinearColor GetBackground() const;
};

/**
 * What protects a folder, a file or a command. It opens with EITHER the code OR the rights:
 *  - Code: typed by the player. The code is written somewhere in the world (a sticky note, the
 *    name of a child on a photo, a date in a diary, a crewmate who tells it). It stays open
 *    afterwards (saved), on every terminal sharing the same LockId.
 *  - RequiredRights: the logged-in account (password or badge) has all of them.
 * Empty Code and empty RequiredRights = not protected.
 */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalLock
{
	GENERATED_BODY()

	/** The password. Case and surrounding spaces are ignored. Empty = no password. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock")
	FString Code;

	/** Knowledge the player gets where the code is found in the world (Knowledge.Code.Brandt).
	 *  When known, the prompt can offer to type it (Project Settings > Terminals > Offer Known Codes).
	 *  Optional: a code read on a sticky note works without it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock")
	FGameplayTag CodeKnowledge;

	/** Rights that open it without the code (badge, admin account). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock")
	FGameplayTagContainer RequiredRights;

	/** Shown above the prompt ("Password hint: my daughter's birthday"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock", meta = (MultiLine = true))
	FText Hint;

	/** Save id shared by every terminal using it. None = <terminal id>.<what it protects>. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock")
	FName LockId;

	/** Wrong codes in a row before the terminal locks itself (and rings). 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock", meta = (ClampMin = "0"))
	int32 MaxAttempts = 3;

	/** How long the terminal stays locked after MaxAttempts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lock", meta = (ClampMin = "0.0"))
	float LockoutSeconds = 30.f;

	bool IsProtected() const { return !Code.IsEmpty() || !RequiredRights.IsEmpty(); }
	bool HasCode() const { return !Code.IsEmpty(); }
};

/** A command an entry runs. Handlers (UTerminalCommandHandler) read the fields they need. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalCommand
{
	GENERATED_BODY()

	/** What to do (Terminal.Command.Ship.Power.Cut...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command", meta = (Categories = "Terminal.Command"))
	FGameplayTag Command;

	/** Main target: a zone, an area, a knowledge, an event tag... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	FGameplayTag Target;

	/** Second target (the zone that pays for a power reroute...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	FGameplayTag TargetB;

	/** Name of an actor linked on the placed terminal (Linked Actors), or an id the handler knows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	FName Link;

	/** Free name (a Blueprint function for Terminal.Command.CallFunction...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	FName Function;

	/** Deck / floor index for zone commands. -1 = every floor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	int32 Floor = -1;

	/** Free number (an elevator stop, a level...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	float Value = 0.f;

	/** Shows the live state at the end of the line (ZONE B ........ ON). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	bool bShowStatus = true;

	/** Seconds of "PROCESSING..." before the result. <0 = Project Settings > Terminals. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Command")
	float Delay = -1.f;
};

UENUM(BlueprintType)
enum class ETerminalEntryKind : uint8
{
	/** Opens another page (a menu, a folder). Target = page id. */
	Page,
	/** Opens a file (mail, log, note). Target = document id. */
	Document,
	/** Runs Command. */
	Command,
	/** Shows a security camera. Target = name of the linked camera actor (Linked Actors). */
	Camera,
	/** Asks a user name and a password (accounts of the definition). */
	Login,
	/** Closes the session (back to guest rights). */
	Logout,
	/** Previous page. */
	Back,
	/** Leaves the terminal. */
	Exit,
	/** Replaced by the live lines the handler of Command gives (missions waiting, teams out...).
	 *  Label is shown when there are none, or no handler (empty = nothing). */
	List
};

/** A line of a menu the player can select. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry")
	ETerminalEntryKind Kind = ETerminalEntryKind::Page;

	/** Page id, document id or camera link name (see Kind). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry")
	FName Target;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry", meta = (EditCondition = "Kind == ETerminalEntryKind::Command || Kind == ETerminalEntryKind::List"))
	FTerminalCommand Command;

	/** Password or rights needed to use this entry (on top of the page's or document's own lock). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry")
	FTerminalLock Lock;

	/** Asked before running ("Cut the power of the crew quarters?"). Empty = no question. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry")
	FText Confirm;

	/** The entry only appears once the player knows this (a hidden maintenance menu...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Entry")
	FGameplayTag RevealedByKnowledge;

	/** Optional step played before the entry opens (a slow boot, later a puzzle). Runs every time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category = "Entry")
	TObjectPtr<UTerminalStep> Step;
};

/** A menu or a folder. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalPage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FText Title;

	/** Text above the entries. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page", meta = (MultiLine = true))
	FText Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	TArray<FTerminalEntry> Entries;

	/** Password or rights to open the page (a protected folder). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FTerminalLock Lock;

	/** Adds a "Back" entry at the end (not on the start page). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	bool bAddBackEntry = true;
};

/** A file: a mail, a log, a note, a report. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalDocument
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document")
	FText Title;

	/** Sender or author (empty = not shown). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document")
	FText From;

	/** Free date text (empty = not shown). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document")
	FText Date;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document", meta = (MultiLine = true))
	FText Body;

	/** Learned when the file is opened (a door code, a sabotage hint, a hidden menu...).
	 *  Published as Event.Knowledge.Learned, so locks and other systems learn it too. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document")
	FGameplayTagContainer Teaches;

	/** Password or rights to open it (a protected file). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Document")
	FTerminalLock Lock;
};

/** A user of the terminal system. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalAccount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FName Id;

	/** Typed at the USER prompt (case ignored). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FString UserName;

	/** Shown once logged in ("Chief engineer H. Brandt"). Empty = UserName. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FText DisplayName;

	/** The password (Code, Code Knowledge, Hint, attempts). Rights are ignored here. Empty code = no password. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FTerminalLock Password;

	/** A badge (key id) that logs this account in by itself when the user carries it. Read by a
	 *  credential provider (the AccessControl bridge looks for a key item opening this id). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FGameplayTag Badge;

	/** What this account may open (Terminal.Rights.Engineering...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FGameplayTagContainer Rights;

	/** Page shown after login. None = the start page. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Account")
	FName HomePage;

	FText GetDisplayName() const { return DisplayName.IsEmpty() ? FText::FromString(UserName) : DisplayName; }
};

// ---------------------------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------------------------

/** Everything a command handler gets. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalCommandContext
{
	GENERATED_BODY()

	/** The terminal actor (ATerminalActor). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<AActor> Terminal = nullptr;

	/** Who is using it. Null when the status is read with nobody at the keyboard. */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<AActor> User = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FTerminalCommand Command;

	/** Command.Link resolved on the terminal's Linked Actors (null if not linked). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<AActor> LinkedActor = nullptr;

	/** Rights of the session (guest + logged-in account). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FGameplayTagContainer Rights;
};

/** What a command answers. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalCommandResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal")
	bool bSuccess = true;

	/** Printed on the screen. Empty = "DONE." or "FAILED.". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal")
	TArray<FText> Lines;

	/** Shows Document, like a file (long texts scroll), instead of Lines. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal")
	bool bOpenDocument = false;

	/** Built by the command: needs no id, teaches nothing, is never locked nor marked as read. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal", meta = (EditCondition = "bOpenDocument"))
	FTerminalDocument Document;

	static FTerminalCommandResult Open(const FTerminalDocument& InDocument);
	static FTerminalCommandResult Ok(const FText& Line = FText::GetEmpty());
	static FTerminalCommandResult Fail(const FText& Line = FText::GetEmpty());
};

/** Live state of a command, shown at the end of its menu line. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalCommandStatus
{
	GENERATED_BODY()

	/** False = nothing to show. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal")
	bool bHasStatus = false;

	/** "ON", "OFF", "FLOOR 2", "NO POWER"... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal")
	FText Text;

	/** Drawn as an alert (blinking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal")
	bool bAlert = false;

	static FTerminalCommandStatus Make(const FText& InText, bool bInAlert = false);
};

// ---------------------------------------------------------------------------------------------
// Screen model (what the session shows, what the view draws)
// ---------------------------------------------------------------------------------------------

UENUM(BlueprintType)
enum class ETerminalLineStyle : uint8
{
	Normal,
	/** Darker (secondary info). */
	Dim,
	/** Brighter (titles). */
	Bright,
	/** Light bar, dark text (selection, header, footer). */
	Inverse,
	/** Blinking (alarms, denied). */
	Alert
};

USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FString Text;

	/** Right-aligned on the same line (a status). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FString RightText;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	ETerminalLineStyle Style = ETerminalLineStyle::Normal;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	ETerminalLineStyle RightStyle = ETerminalLineStyle::Normal;

	FTerminalLine() = default;
	FTerminalLine(const FString& InText, ETerminalLineStyle InStyle = ETerminalLineStyle::Normal)
		: Text(InText), Style(InStyle) {}
};

/** One frame of terminal: header bar, body lines, footer bar, cursor, optional picture. */
USTRUCT(BlueprintType)
struct TERMINALS_API FTerminalScreen
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FString Header;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FString HeaderRight;

	/** Body lines, at most Rows - 2. */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	TArray<FTerminalLine> Lines;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	FString Footer;

	/** Blinking block cursor in the body (-1 = none). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	int32 CursorLine = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	int32 CursorColumn = 0;

	/** A camera picture filling the body (null = none). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<UTexture> Picture = nullptr;

	/** Black screen (no power). */
	UPROPERTY(BlueprintReadOnly, Category = "Terminal")
	bool bOff = false;

	/** Characters of the body that can be typed out (for the reveal). */
	int32 CountBodyChars() const;
};

/** Keys a terminal understands (keyboard and gamepad are mapped to these). */
UENUM(BlueprintType)
enum class ETerminalKey : uint8
{
	None,
	/** A printable character (see the Char argument). */
	Char,
	Up,
	Down,
	Left,
	Right,
	PageUp,
	PageDown,
	Enter,
	/** Backspace: erases, or goes back when nothing is typed. */
	Erase,
	/** Escape: cancels / goes back / leaves. */
	Cancel,
	/** Tab: types a known code. */
	Complete
};
