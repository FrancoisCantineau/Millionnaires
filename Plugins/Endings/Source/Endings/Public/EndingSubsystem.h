#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "EndingScriptAsset.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EndingSubsystem.generated.h"

class UGameplayEventBus;
struct FEventContext;

USTRUCT()
struct ENDINGS_API FEndingSaveData
{
	GENERATED_BODY()

	/** None = the player does not know enough yet. */
	UPROPERTY()
	FName Stage;

	/** Game seconds left before the next stage. <0 = not waiting. */
	UPROPERTY()
	double WaitLeft = -1.0;

	UPROPERTY()
	FGameplayTagContainer Known;

	/** Counters, and choices made (1). */
	UPROPERTY()
	TMap<FName, int32> Facts;

	/** "Fact/Name" already counted. */
	UPROPERTY()
	TArray<FString> Counted;

	/** Chosen, epilogue not shown yet. */
	UPROPERTY()
	FName Pending;

	/** Epilogues shown. */
	UPROPERTY()
	TArray<FName> Seen;
};

/** A choice as it stands, from one place. */
struct ENDINGS_API FEndingOffer
{
	FEndingChoice Choice;
	/** What is missing, one per line. Empty = it can be made. */
	FText Missing;

	bool IsOpen() const { return Missing.IsEmpty(); }
};

/** An epilogue with only the pages that are true in this game. */
struct ENDINGS_API FEndingShow
{
	FName Id;
	FText Title;
	TArray<FText> Pages;
	FText GoingOn;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEndingStageChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnEndingShow, const FEndingShow&);
/** Set bHandled to true once a new game is on its way. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnEndingNewGame, bool& /*bInOutHandled*/);

/**
 * Where the game stands with its end (global save record "Endings"). All of it comes from Project Settings >
 * Endings > Script: nothing begins before the player knows enough, nothing ends unless they choose it, and
 * after an epilogue the game goes on where it was.
 *
 * Whoever shows the choices (a terminal, a door...) gives the name of its place to GetOffers and Choose.
 *
 * Console: ending.status, ending.learn <tag>, ending.choose <id> [place], ending.arrive, ending.show <id>, ending.reset.
 */
UCLASS()
class ENDINGS_API UEndingSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	static UEndingSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Null when Project Settings name none. */
	UFUNCTION(BlueprintPure, Category = "Endings")
	UEndingScriptAsset* GetScript() const;

	/** Null before the first stage. */
	const FEndingStage* GetStage() const;

	/** Game seconds left, <0 when nothing is on its way. */
	UFUNCTION(BlueprintPure, Category = "Endings")
	double GetWaitLeft() const;

	/** What the player can decide from Place, what is still missing included. */
	TArray<FEndingOffer> GetOffers(FName Place) const;

	/** False: not offered from there now, or something is missing (OutAnswer says what). */
	UFUNCTION(BlueprintCallable, Category = "Endings")
	bool Choose(FName ChoiceId, FName Place, AActor* Who, FText& OutAnswer);

	UFUNCTION(BlueprintPure, Category = "Endings")
	int32 GetFact(FName Fact) const { return Data.Facts.FindRef(Fact); }

	UFUNCTION(BlueprintPure, Category = "Endings")
	bool Knows(FGameplayTag Knowledge) const { return Data.Known.HasTagExact(Knowledge); }

	UFUNCTION(BlueprintPure, Category = "Endings")
	bool HasSeen(FName Epilogue) const { return Data.Seen.Contains(Epilogue); }

	/** False: no such epilogue. */
	bool Describe(FName Epilogue, FEndingShow& Out) const;

	/** Shows an epilogue now. */
	UFUNCTION(BlueprintCallable, Category = "Endings")
	bool Show(FName Epilogue);

	/** The wait is over now (a cheat, a scripted moment). */
	UFUNCTION(BlueprintCallable, Category = "Endings")
	void EndWait();

	/** False: nobody can start one, do not offer it. */
	bool CanStartNewGame() const { return OnNewGame.IsBound(); }
	bool StartNewGame();

	/** Forgets everything. */
	UFUNCTION(BlueprintCallable, Category = "Endings")
	void ResetEndings();

	/** Another stage, a loaded save included. */
	UPROPERTY(BlueprintAssignable, Category = "Endings")
	FOnEndingStageChanged OnStageChanged;

	/** The screen shows this. */
	FOnEndingShow OnShow;

	FOnEndingNewGame OnNewGame;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	void HandleKnowledge(const FEventContext& Context);
	void HandleCounter(FName Fact, const FEventContext& Context);
	void EnterStage(FName StageId);
	void WaitFor(double GameSeconds);
	void StopWaiting();
	/** Shows Data.Pending after the delay of the settings. */
	void ArmEpilogue();
	void ShowPending();
	APlayerController* GetPlayer() const;
	void Apply(const FEndingSaveData& NewData);
	UGameplayEventBus* GetBus() const;

	UPROPERTY(Transient)
	mutable TObjectPtr<UEndingScriptAsset> Script;

	FEndingSaveData Data;

	/** On the game clock. 0 = not waiting. */
	int32 WaitHandle = 0;
	FTimerHandle EpilogueTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Subscriptions;
};
