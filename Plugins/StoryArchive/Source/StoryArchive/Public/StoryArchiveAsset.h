#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "StoryArchiveAsset.generated.h"

/** How the player comes across a fragment. */
UENUM(BlueprintType)
enum class EStoryFragmentKind : uint8
{
	/** A page held in the hand. */
	Paper,
	/** Something to look at closely. */
	Object,
	/** A voice left on a recorder. */
	Recorder,
	/** A file on a terminal. */
	Terminal,
	/** Noticed by the player when something happens. */
	Seen,
	/** Heard: its Spoken lines. */
	Announcement,
	/** Someone told or handed it. */
	Told
};

USTRUCT(BlueprintType)
struct STORYARCHIVE_API FStorySpokenLine
{
	GENERATED_BODY()

	/** Who says it, by id (Project Settings of whoever plays it). None = nobody in particular: a loudspeaker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line")
	FName Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Line")
	FText Text;
};

/** One piece of the story. */
USTRUCT(BlueprintType)
struct STORYARCHIVE_API FStoryFragment
{
	GENERATED_BODY()

	/** Stable (saved). A document or a terminal file with the same id finds it when read. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	EStoryFragmentKind Kind = EStoryFragmentKind::Paper;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FText Author;

	/** Date as shown ("Day 12"). Empty = undated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FText Date;

	/** Place in the timeline (any growing number). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment", meta = (MultiLine = true))
	FText Body;

	/** Questions it helps to answer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment", meta = (Categories = "Story.Thread"))
	FGameplayTagContainer Threads;

	/** What the file says of it once something found points to it, before it is found itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment", meta = (MultiLine = true))
	FText Lead;

	/** Fragments this one points to: their Lead shows once this one is found. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	TArray<FName> PointsTo;

	/** Where it is (information, for tools and maps). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** What it teaches (a code...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FGameplayTagContainer Teaches;

	/** Found by itself when this bus event comes with all of TriggerTags. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FGameplayTag TriggerEvent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	FGameplayTagContainer TriggerTags;

	/** Seconds between a trigger and the page or the voice. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment", meta = (ClampMin = "0.0", Units = "s"))
	float PresentationDelay = 0.f;

	/** Said aloud when it is found by a trigger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fragment")
	TArray<FStorySpokenLine> Spoken;
};

/** One question the player answers by putting fragments together. */
USTRUCT(BlueprintType)
struct STORYARCHIVE_API FStoryThread
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread", meta = (Categories = "Story.Thread"))
	FGameplayTag Tag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread", meta = (MultiLine = true))
	FText Question;

	/** Fragments of the thread to find before it can be put together... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread", meta = (ClampMin = "1"))
	int32 Needed = 3;

	/** ...these among them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread")
	TArray<FName> Must;

	/** What the player understands, once they put it together. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread", meta = (MultiLine = true))
	FText Conclusion;

	/** What understanding it teaches (reveals a hidden file...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thread")
	FGameplayTagContainer Teaches;
};

/** The whole story, as data. */
UCLASS(BlueprintType)
class STORYARCHIVE_API UStoryArchiveAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** In the order they are shown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story", meta = (TitleProperty = "Title"))
	TArray<FStoryThread> Threads;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story", meta = (TitleProperty = "Id"))
	TArray<FStoryFragment> Fragments;

	const FStoryFragment* FindFragment(FName Id) const;
	const FStoryThread* FindThread(const FGameplayTag& Tag) const;
};
