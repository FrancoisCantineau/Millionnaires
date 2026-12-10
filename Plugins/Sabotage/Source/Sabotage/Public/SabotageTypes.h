#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SabotageTypes.generated.h"

UENUM(BlueprintType)
enum class ESabotageActPhase : uint8
{
	/** No act in progress. */
	None,
	/** The culprit is at the site: the player can still catch it. */
	Preparing,
	/** Done: the damage is there, a clue too. */
	Committed,
	/** The player arrived in time. */
	Interrupted
};

UENUM(BlueprintType)
enum class ESabotageFactSource : uint8
{
	/** A clue examined at a site. */
	Clue,
	/** The culprit was caught in the act. */
	CaughtInAct,
	/** A document, a log, a recording. */
	Document,
	/** Anything else (a script, a bridge). */
	Other
};

/** What the board says about a suspect. */
UENUM(BlueprintType)
enum class ESabotageSuspectStatus : uint8
{
	/** Not met yet: not on the board. */
	Unknown,
	/** Still possible. */
	Suspect,
	/** A known trait or an alibi rules it out. */
	Cleared,
	/** Wrongly accused. */
	Accused,
	/** Rightly accused: case solved. */
	Culprit
};

/** One act of the culprit. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageAct
{
	GENERATED_BODY()

	/** 0 for the first act of the case. -1 = none. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	int32 Index = -1;

	/** Index in the case's Acts. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	int32 SpecIndex = -1;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag ActTag;

	/** Site where it happens (None if no site of its zone was loaded). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FName SiteId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag Zone;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	ESabotageActPhase Phase = ESabotageActPhase::None;

	/** Game clock time the preparation started. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	double PrepareStartTime = 0.0;

	/** Game clock time the act happens (or happened). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	double CommitTime = 0.0;

	FName GetActId() const { return FName(*FString::Printf(TEXT("Act%d"), Index)); }
};

/** Something known for sure about the culprit. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageFact
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag Trait;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	ESabotageFactSource Source = ESabotageFactSource::Clue;

	/** Act it comes from (-1 if none). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	int32 ActIndex = -1;
};

/** A suspect was seen elsewhere while an act was being prepared. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageAlibi
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FName SuspectId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	int32 ActIndex = -1;
};

/** Someone's claim about the culprit. True or not: only the investigation can tell. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageTestimony
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FName SpeakerId;

	/** "The culprit ..." + the trait's label. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag ClaimedTrait;

	/** Kept for the save and the end of the case. Not shown before the case is solved. */
	UPROPERTY(SaveGame)
	bool bTruthful = true;
};

/** A free note on the board ("did not answer during the black-out"). */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotageNote
{
	GENERATED_BODY()

	/** Suspect it is about (None = general). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FName SuspectId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FText Text;
};

/** A clue left by an act, waiting at its site. */
USTRUCT(BlueprintType)
struct SABOTAGE_API FSabotagePlacedClue
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FName ClueId;

	/** None until a site of Zone is loaded and takes it. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FName SiteId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag Zone;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	FGameplayTag Trait;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	int32 ActIndex = -1;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Sabotage")
	bool bFound = false;
};

/** Everything the save keeps (global record "Sabotage"). In a save, NextActTime and the current
 *  act's times are stored relative to the clock (seconds from now), like incidents' ages. */
USTRUCT()
struct SABOTAGE_API FSabotageSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FSoftObjectPath Case;

	UPROPERTY(SaveGame)
	FName CulpritId;

	UPROPERTY(SaveGame)
	bool bActive = false;

	UPROPERTY(SaveGame)
	bool bSolved = false;

	/** Too many wrong accusations: the culprit got away. */
	UPROPERTY(SaveGame)
	bool bLost = false;

	UPROPERTY(SaveGame)
	int32 ActsDone = 0;

	UPROPERTY(SaveGame)
	double NextActTime = 0.0;

	UPROPERTY(SaveGame)
	FSabotageAct CurrentAct;

	UPROPERTY(SaveGame)
	TArray<FSabotageFact> Facts;

	UPROPERTY(SaveGame)
	TArray<FSabotageAlibi> Alibis;

	UPROPERTY(SaveGame)
	TArray<FSabotageTestimony> Testimonies;

	UPROPERTY(SaveGame)
	TArray<FSabotageNote> Notes;

	UPROPERTY(SaveGame)
	TArray<FSabotagePlacedClue> Clues;

	UPROPERTY(SaveGame)
	TArray<FName> KnownSuspects;

	UPROPERTY(SaveGame)
	TArray<FName> Accused;
};
