#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "EndingScriptAsset.generated.h"

/** Something the player must know for a choice. */
USTRUCT(BlueprintType)
struct ENDINGS_API FEndingNeed
{
	GENERATED_BODY()

	/** Learned with the knowledge event (Project Settings > Endings). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Need")
	FGameplayTag Knows;

	/** Not asked from these places. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Need")
	TArray<FName> NotAskedAt;

	/** What to tell the player as long as it is missing. Empty = the choice is not shown at all. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Need", meta = (MultiLine = true))
	FText Missing;
};

/** Something the player can decide. */
USTRUCT(BlueprintType)
struct ENDINGS_API FEndingChoice
{
	GENERATED_BODY()

	/** Stable (saved), one of a kind in the whole script. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FText Label;

	/** Asked before. Empty = no question. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice", meta = (MultiLine = true))
	FText Confirm;

	/** Answered once chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice", meta = (MultiLine = true))
	FText Result;

	/** Only from these places. Empty = from any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	TArray<FName> Places;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	TArray<FEndingNeed> Needs;

	/** Sent with Event.Ending.Chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FGameplayTagContainer Tags;

	/** Stage that follows. None = stays in this one: the choice can be made again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FName GoesTo;

	/** Epilogue shown. None = none yet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FName Ending;
};

/** Where things stand. */
USTRUCT(BlueprintType)
struct ENDINGS_API FEndingStage
{
	GENERATED_BODY()

	/** Stable (saved). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage", meta = (MultiLine = true))
	FText Body;

	/** Sent with Event.Ending.Stage. Empty = the stage begins in silence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FGameplayTagContainer Tags;

	/** Published with the knowledge event when it begins (someone has something new to say...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FGameplayTagContainer Teaches;

	/** In-game hours before AfterWait begins by itself. 0 = waits for a choice. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage", meta = (ClampMin = "0.0"))
	float WaitHours = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FName AfterWait;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage", meta = (TitleProperty = "Id"))
	TArray<FEndingChoice> Choices;
};

/** Counts something that happens during the game, for the epilogue. */
USTRUCT(BlueprintType)
struct ENDINGS_API FEndingCounter
{
	GENERATED_BODY()

	/** Stable (saved). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	FName Fact;

	/** Bus event, by name: ignored when the plugin that sends it is absent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	FName Event;

	/** Only when it carries all of these. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	FGameplayTagContainer WithTags;

	/** The same Name counts once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Counter")
	bool bOncePerName = false;
};

/** A page is only shown when this is true. */
USTRUCT(BlueprintType)
struct ENDINGS_API FEndingCondition
{
	GENERATED_BODY()

	/** A counter, or a choice (1 once made). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	FName Fact;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	int32 Min = 1;

	/** -1 = no upper limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	int32 Max = -1;
};

USTRUCT(BlueprintType)
struct ENDINGS_API FEndingPage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page", meta = (MultiLine = true))
	FText Text;

	/** All of them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	TArray<FEndingCondition> Conditions;
};

/** One way it can end. */
USTRUCT(BlueprintType)
struct ENDINGS_API FEndingEpilogue
{
	GENERATED_BODY()

	/** Stable (saved). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	FName Id;

	/** On the last page. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TArray<FEndingPage> Pages;

	/** On the last page: what going on means ("The door is still closed. None of this has happened."). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending", meta = (MultiLine = true))
	FText GoingOn;
};

/** How the game can end, as data. */
UCLASS(BlueprintType)
class ENDINGS_API UEndingScriptAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The first stage begins once the player knows all of these. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Endings")
	FGameplayTagContainer StartsWith;

	/** The first one is where it starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Endings", meta = (TitleProperty = "Id"))
	TArray<FEndingStage> Stages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Endings", meta = (TitleProperty = "Id"))
	TArray<FEndingEpilogue> Epilogues;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Endings", meta = (TitleProperty = "Fact"))
	TArray<FEndingCounter> Counters;

	const FEndingStage* FindStage(FName Id) const;
	const FEndingEpilogue* FindEpilogue(FName Id) const;
};
