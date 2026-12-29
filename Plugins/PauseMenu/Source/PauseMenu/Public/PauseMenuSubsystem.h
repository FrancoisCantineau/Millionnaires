#pragma once

#include "CoreMinimal.h"
#include "PauseMenuTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "PauseMenuSubsystem.generated.h"

class APawn;
class APlayerController;
class SWidget;
class UPauseMenuOptions;
class UPauseMenuWidget;

/** What the menu says about the saved game. Without a bridge: no Save, no Load. */
struct FPauseMenuSave
{
	/** Someone keeps the saves. */
	bool bSupported = false;
	/** Now is a good moment. */
	bool bCanSave = false;
	/** There is something to load. */
	bool bAvailable = false;
	/** The date... May be empty. */
	FText Detail;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnPauseMenuDescribeSave, FPauseMenuSave& /*InOutSave*/);
/** Set bDone to true if it worked. For Load: the game is on its way to another level. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPauseMenuDo, bool& /*bInOutDone*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPauseMenuGather, FPauseMenuRows& /*Rows*/);
/** None once the menu is closed. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPauseMenuPage, FName /*Page*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnPauseMenuPawn, APawn* /*Pawn*/);

/**
 * The pause menu: Resume, Save, Load, Options, Quit. The game is paused behind it.
 *
 * Opens on the keys of the settings while the player has the controls; a screen that keeps the keyboard
 * for itself (a terminal...) keeps Escape too. On closing, the cursor, the input mode and the focus go back
 * to what they were.
 *
 * Knows no save system (OnDescribeSave, OnSave, OnLoad) and lets anyone add options (OnGatherOptions):
 * see the bridges. OpenOptions shows the options alone, for a title screen.
 *
 * Console: menu.open, menu.options, menu.close, menu.status, menu.reset.
 */
UCLASS()
class PAUSEMENU_API UPauseMenuSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPauseMenuSubsystem* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Pause Menu")
	bool Open();

	/** The options alone; leaving them closes the menu. */
	UFUNCTION(BlueprintCallable, Category = "Pause Menu")
	bool OpenOptions();

	UFUNCTION(BlueprintCallable, Category = "Pause Menu")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Pause Menu")
	bool IsOpen() const { return Widget != nullptr; }

	FOnPauseMenuDescribeSave OnDescribeSave;
	FOnPauseMenuDo OnSave;
	FOnPauseMenuDo OnLoad;
	/** Add rows and pages. */
	FOnPauseMenuGather OnGatherOptions;
	FOnPauseMenuPage OnPageShown;
	/** The player has another body, or their first one (never null). Options kept on the character are applied here. */
	FOnPauseMenuPawn OnPlayerPawnChanged;

	UPauseMenuOptions* GetOptions() const;
	APawn* GetPlayerPawn() const { return LastPawn.Get(); }

	// ---- For the widget ----

	void BuildPage(FName Page, FPauseMenuPageContent& Out);
	void NotifyPageShown(FName Page);
	/** A page is left, for another one or for the game. */
	void NotifyPageLeft(FName Page, FName Next);
	/** Something to tell the player on the current page. */
	const FText& GetNotice() const { return Notice; }
	void SetNotice(const FText& Text) { Notice = Text; }

	//~ UWorldSubsystem, FTickableGameObject
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool Show(FName RootPage);
	APlayerController* GetPlayer() const;
	FPauseMenuSave DescribeSave() const;
	void BuildMain(FPauseMenuPageContent& Out);
	void BuildQuit(FPauseMenuPageContent& Out);
	void BuildOptionPage(FName Page, FPauseMenuPageContent& Out);
	bool SaveGame();
	void LoadGame();
	void QuitGame();
	void GiveInputBack();
	void WatchPlayer(const APlayerController& Player);

	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuWidget> Widget;

	FText Notice;
	TWeakObjectPtr<APawn> LastPawn;

	/** What had the keyboard before the menu. */
	TWeakPtr<SWidget> PreviousFocus;
	bool bHadCursor = false;
	bool bHadUIOnly = false;
	bool bPausedByUs = false;
};
