#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TitleScreenSubsystem.generated.h"

class APlayerController;
class UTitleScreenWidget;
class UWorld;

/** What the title screen says about the game that can be continued. */
struct FTitleScreenSave
{
	bool bAvailable = false;
	/** Under the button (the date...). May be empty. */
	FText Detail;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTitleDescribeSave, FTitleScreenSave& /*InOutSave*/);
/** Set bHandled to true once the game is on its way: the screen then stays until the new level replaces it. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTitleContinue, bool& /*bInOutHandled*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTitleNewGame, const FString& /*LevelName*/, bool& /*bInOutHandled*/);

/**
 * Continue / New game / Quit, over the first level of the game, which waits paused behind.
 *
 * Knows no save system. Without a bridge there is no Continue, and New game simply lets the player in.
 * New game right after the launch never reopens the level: it has not been played yet.
 *
 * Console: title.show, title.close.
 */
UCLASS()
class TITLESCREEN_API UTitleScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Puts the screen up now, whatever the settings say. False: no local player yet. */
	UFUNCTION(BlueprintCallable, Category = "Title Screen")
	bool Show();

	/** Takes it away and gives the game back to the player. */
	UFUNCTION(BlueprintCallable, Category = "Title Screen")
	void Close();

	/** On screen, or about to be at launch: nobody is playing. */
	UFUNCTION(BlueprintPure, Category = "Title Screen")
	bool IsHoldingGame() const { return bWaitingToShow || bOpen; }

	/** Not at this launch (the game resumes by itself...). Call it before the first level is ready. */
	UFUNCTION(BlueprintCallable, Category = "Title Screen")
	void SkipLaunch() { bLaunchDone = true; }

	/** False: there is nothing to continue. */
	UFUNCTION(BlueprintPure, Category = "Title Screen")
	bool GetSave(FText& OutDetail) const;

	/** False: it could not be done, the screen stays. */
	UFUNCTION(BlueprintCallable, Category = "Title Screen")
	bool Continue();

	UFUNCTION(BlueprintCallable, Category = "Title Screen")
	void NewGame();

	UFUNCTION(BlueprintCallable, Category = "Title Screen")
	void Quit();

	FOnTitleDescribeSave OnDescribeSave;
	FOnTitleContinue OnContinue;
	FOnTitleNewGame OnNewGame;

private:
	void HandleWorldReady(UWorld* World);
	void TryShowAtLaunch();
	APlayerController* GetPlayer() const;
	/** Mouse and keys back to the game. The game viewport keeps this from one level to the next. */
	void GiveInputBack() const;
	/** Another level is on its way: the screen is no longer ours to close. */
	void LeaveForNextLevel();

	UPROPERTY(Transient)
	TObjectPtr<UTitleScreenWidget> Widget;

	FDelegateHandle WorldHandle;
	int32 TriesLeft = 0;
	bool bLaunchDone = false;
	bool bWaitingToShow = false;
	bool bOpen = false;
	/** The level behind has not been played. */
	bool bFreshLevel = false;
	bool bPausedByUs = false;
};
