#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TerminalTypes.h"
#include "TerminalSession.generated.h"

class ATerminalActor;
class FTerminalLetterGrid;
class UTerminalDefinition;
class UTerminalStep;
class UTerminalSubsystem;

/** What the terminal is doing. */
UENUM(BlueprintType)
enum class ETerminalMode : uint8
{
	/** No power: black screen. */
	Off,
	Booting,
	Menu,
	Document,
	/** Typing a password, a user name. */
	Prompt,
	/** Yes / no question. */
	Confirm,
	/** "PROCESSING..." */
	Busy,
	/** Result or refusal; any key goes on. */
	Message,
	Camera,
	/** An entry's step (UTerminalStep) has the screen. */
	Step,
	/** Interference: the connection dropped. */
	SignalLost
};

/** Sounds the session asks the terminal actor to play. */
UENUM(BlueprintType)
enum class ETerminalSound : uint8
{
	Key,
	Accept,
	Deny,
	Alarm,
	Boot
};

DECLARE_MULTICAST_DELEGATE(FOnTerminalSessionExit);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTerminalSessionSound, ETerminalSound);

/**
 * The program running on one terminal: pages, files, password prompts, login, commands,
 * cameras, steps, power and interference. Owned by ATerminalActor; keeps its state while
 * nobody uses it (the page stays on screen). Builds an FTerminalScreen the view draws.
 *
 * Keys: Up / Down select or scroll, Enter opens, 1-9 opens the n-th entry, Backspace erases or
 * goes back, Escape cancels / goes back / leaves, Tab types a password the player has learned,
 * Left / Right change camera, Y / O / N answer questions.
 * With a gamepad in hand (PlayerDevice), a prompt shows letters to pick, and the help lines name its buttons.
 */
UCLASS(BlueprintType)
class TERMINALS_API UTerminalSession : public UObject
{
	GENERATED_BODY()

public:
	void Setup(ATerminalActor* InTerminal, UTerminalDefinition* InDefinition);

	/** Someone sits at the terminal. */
	void Open(AActor* InUser);

	/** They left (typed text and questions are dropped, the page stays). */
	void Close();

	void Tick(float DeltaSeconds);

	void HandleKey(ETerminalKey Key, const FString& Char);

	/** Power lost: black screen. Power back: the terminal boots again. */
	void SetPowered(bool bInPowered);

	/** 1 = clean signal; lower = static, garbled letters and, under the threshold of Project
	 *  Settings > Terminals, dropped connections. */
	void SetSignalQuality(float InQuality);

	// ---- Reading -------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Terminal")
	const FTerminalScreen& GetScreen() const { return Screen; }

	/** Body characters typed out so far (the view hides the rest). */
	UFUNCTION(BlueprintPure, Category = "Terminal")
	float GetRevealedChars() const { return RevealedChars; }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	float GetSignalQuality() const { return SignalQuality; }

	/** 0 = off, 1 = on; in between while the tube turns on or off. */
	UFUNCTION(BlueprintPure, Category = "Terminal")
	float GetPowerLevel() const { return PowerLevel; }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	ETerminalMode GetMode() const { return Mode; }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	bool IsInUse() const { return User.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	AActor* GetUser() const { return User.Get(); }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	FName GetAccountId() const { return AccountId; }

	/** Guest rights + the logged-in account's. */
	UFUNCTION(BlueprintPure, Category = "Terminal")
	FGameplayTagContainer GetRights() const;

	UFUNCTION(BlueprintPure, Category = "Terminal")
	FName GetCurrentPageId() const { return PageStack.Num() > 0 ? PageStack.Last() : NAME_None; }

	/** Seconds in the current mode. */
	UFUNCTION(BlueprintPure, Category = "Terminal")
	float GetModeTime() const { return ModeTime; }

	const FTerminalTheme& GetTheme() const;
	ATerminalActor* GetTerminal() const { return Terminal.Get(); }
	UTerminalDefinition* GetDefinition() const { return Definition; }

	/** Text as the screen shows it (capitals if the theme says so). */
	FString Display(const FText& Text) const;
	FString Display(const FString& Text) const;

	/** Splits Text into lines of at most the theme's columns (words kept whole when possible). */
	TArray<FString> Wrap(const FString& Text, int32 Indent = 0) const;

	/** Body lines available (rows minus header and footer). */
	int32 GetBodyRows() const;
	int32 GetColumns() const;

	/** Rebuilds the screen now (steps call it when their lines change). */
	void RefreshScreen() { RebuildScreen(false); }

	/** The session wants the user out (Escape on the start page, Exit entry). */
	FOnTerminalSessionExit OnExitRequested;

	FOnTerminalSessionSound OnSound;

private:
	// ---- Flow ----
	void SetMode(ETerminalMode NewMode, bool bAnimateText = true);
	void StartBoot();
	void FinishBoot();
	void GoToStart();
	void OpenPage(FName PageId, bool bPush = true);
	void GoBack();
	void ActivateSelected();
	void ActivateEntryAt(int32 VisibleIndex);
	void ActivateEntry(const FTerminalEntry& Entry, FName LockKey);
	void RunEntryStep();
	void DoEntryAction();
	void OpenDocument(FName DocumentId);
	void RunCommand(const FTerminalCommand& Command);
	void OpenCamera(FName Link);
	void StopCamera();
	void StartLogin();
	void LoginAs(FName AccountId, bool bByBadge);
	void Logout();
	void TryBadgeLogin();
	void LoseSignal();

	/** Opens Lock (already open, rights, or a password prompt), then runs OnGranted. */
	void RequestAccess(const FTerminalLock& Lock, FName LockKey, const FString& What, TFunction<void()> OnGranted);
	void SubmitPrompt();
	void TypeInPrompt(ETerminalKey Key, const FString& Char);
	/** True if the letters took the key. OutKey and OutChar: what they typed, as if on a keyboard. */
	bool PickLetter(ETerminalKey Key, ETerminalKey& OutKey, FString& OutChar);
	/** The player took the keyboard, or the gamepad: other help lines. */
	void HandleDeviceChanged();
	void ShowMessage(const TArray<FString>& InLines, ETerminalLineStyle Style, TFunction<void()> OnDone = nullptr);
	void StartBusy(const FString& Text, float Seconds, TFunction<void()> OnDone);
	void ReturnToMenu();
	void Publish(const struct FGameplayTag& EventTag, FName Name, const FGameplayTagContainer& Tags = FGameplayTagContainer(), float Magnitude = 0.f) const;

	// ---- Helpers ----
	struct FVisibleEntry
	{
		/** Index in the page's entries; INDEX_NONE = the automatic Back entry. */
		int32 Index = INDEX_NONE;
		FTerminalEntry Entry;
	};
	const struct FTerminalPage* GetCurrentPage() const;
	TArray<FVisibleEntry> GetVisibleEntries() const;
	bool IsEntryOpen(const FTerminalEntry& Entry, FName LockKey) const;
	bool IsLockOpen(const FTerminalLock& Lock, FName LockKey) const;
	FName MakeLockKey(const FTerminalLock& Lock, const FString& Suffix) const;
	FName MakeDocumentKey(FName DocumentId) const;
	FTerminalCommandContext MakeCommandContext(const FTerminalCommand& Command) const;
	TArray<FName> GetCameraLinks() const;
	UTerminalSubsystem* GetTerminalSubsystem() const;
	FString GetTerminalIdString() const;
	FString PadWithStatus(const FString& Left, const FString& Right) const;

	// ---- Screen ----
	void RebuildScreen(bool bAnimateText);
	void BuildMenu(FTerminalScreen& Out);
	void BuildDocument(FTerminalScreen& Out);
	void BuildPrompt(FTerminalScreen& Out);
	void BuildCamera(FTerminalScreen& Out);
	void AddWrapped(FTerminalScreen& Out, const FString& Text, ETerminalLineStyle Style, int32 Indent = 0) const;
	FString GetHeaderRight() const;

	// ---- State ----
	TWeakObjectPtr<ATerminalActor> Terminal;

	UPROPERTY()
	TObjectPtr<UTerminalDefinition> Definition;

	TWeakObjectPtr<AActor> User;

	ETerminalMode Mode = ETerminalMode::Off;
	float ModeTime = 0.f;
	bool bPowered = true;
	bool bBooted = false;
	float PowerLevel = 0.f;
	float SignalQuality = 1.f;
	float StatusTimer = 0.f;

	FTerminalScreen Screen;
	float RevealedChars = 0.f;

	TArray<FName> PageStack;
	TMap<FName, int32> SelectionByPage;
	FName AccountId;

	// Document
	FName OpenDocumentId;
	/** Written by a command, shown when OpenDocumentId is none. */
	FTerminalDocument LiveDocument;
	int32 DocumentScroll = 0;

	// Prompt
	enum class EPromptKind : uint8 { Code, UserName, Password };
	EPromptKind PromptKind = EPromptKind::Code;
	FString Typed;
	/** Letters to pick with a gamepad, under the prompt. */
	TSharedPtr<FTerminalLetterGrid> Letters;
	FDelegateHandle DeviceHandle;
	FString PromptTitle;
	FString PromptError;
	FTerminalLock PromptLock;
	FName PromptLockKey;
	FName PendingAccount;
	bool bPendingAccountExists = false;
	TFunction<void()> OnPromptGranted;

	// Confirm / Message / Busy
	FString ConfirmQuestion;
	TFunction<void()> OnConfirmed;
	TArray<FString> MessageLines;
	ETerminalLineStyle MessageStyle = ETerminalLineStyle::Normal;
	TFunction<void()> OnMessageDone;
	FString BusyText;
	float BusyRemaining = 0.f;
	TFunction<void()> OnBusyDone;

	// Entry being opened
	FTerminalEntry PendingEntry;

	// Step
	UPROPERTY()
	TObjectPtr<UTerminalStep> ActiveStep;

	// Camera
	FName CameraLink;

	// Boot
	TArray<FString> BootLines;

	// Signal lost
	float SignalLostRemaining = 0.f;
	ETerminalMode ModeBeforeOff = ETerminalMode::Menu;
};
