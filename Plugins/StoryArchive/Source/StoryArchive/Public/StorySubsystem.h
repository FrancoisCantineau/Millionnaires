#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "StoryArchiveAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StorySubsystem.generated.h"

class UGameplayEventBus;
struct FEventContext;

/** Where the player is with a question. */
UENUM(BlueprintType)
enum class EStoryThreadState : uint8
{
	/** Nothing found yet: the question itself is unknown. */
	Unknown,
	/** Started, pieces are missing. */
	Open,
	/** Everything needed is there: the player can put it together. */
	Ready,
	Deduced
};

USTRUCT()
struct STORYARCHIVE_API FStorySaveData
{
	GENERATED_BODY()

	/** In the order they were found. */
	UPROPERTY()
	TArray<FName> Found;

	UPROPERTY()
	FGameplayTagContainer Deduced;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStoryFragmentFound, FName, FragmentId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStoryThreadDeduced, FGameplayTag, Thread);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStoryChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnStoryFragmentPresented, const FStoryFragment&);

/**
 * What the player knows of the story (global save record "Story").
 *
 * A fragment is found when something with its id is read (Project Settings > Story Archive > Read Events),
 * when its trigger event comes, or with FindFragment. It shows its threads, and the leads to the fragments it
 * points to. When enough of a thread is found the player, not the game, puts it together (Deduce).
 *
 * Console: story.status, story.find <id|all>, story.deduce <tag|all>, story.reset.
 */
UCLASS()
class STORYARCHIVE_API UStorySubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	static UStorySubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Null when Project Settings name none. */
	UFUNCTION(BlueprintPure, Category = "Story")
	UStoryArchiveAsset* GetArchive() const;

	/** The player has it now. False if they already had, or if it does not exist. */
	UFUNCTION(BlueprintCallable, Category = "Story")
	bool FindFragment(FName FragmentId, AActor* Finder = nullptr);

	UFUNCTION(BlueprintPure, Category = "Story")
	bool HasFragment(FName FragmentId) const { return Data.Found.Contains(FragmentId); }

	/** Something found points to it, and it is not found yet. */
	UFUNCTION(BlueprintPure, Category = "Story")
	bool IsLead(FName FragmentId) const;

	UFUNCTION(BlueprintPure, Category = "Story")
	EStoryThreadState GetThreadState(FGameplayTag Thread) const;

	/** Fragments of the thread found so far. */
	UFUNCTION(BlueprintPure, Category = "Story")
	int32 GetThreadFound(FGameplayTag Thread) const;

	/** The player puts it together. False when pieces are missing. */
	UFUNCTION(BlueprintCallable, Category = "Story")
	bool Deduce(FGameplayTag Thread, AActor* Who = nullptr);

	/** Found fragments, oldest first in the story. Thread = only that one (invalid = all). */
	TArray<const FStoryFragment*> GetFound(const FGameplayTag& Thread = FGameplayTag()) const;

	/** Fragments to look for. Thread = only that one (invalid = all). */
	TArray<const FStoryFragment*> GetLeads(const FGameplayTag& Thread = FGameplayTag()) const;

	UFUNCTION(BlueprintCallable, Category = "Story")
	void ResetStory();

	UPROPERTY(BlueprintAssignable, Category = "Story")
	FOnStoryFragmentFound OnFragmentFound;

	UPROPERTY(BlueprintAssignable, Category = "Story")
	FOnStoryThreadDeduced OnThreadDeduced;

	/** Anything changed, a loaded save included. */
	UPROPERTY(BlueprintAssignable, Category = "Story")
	FOnStoryChanged OnStoryChanged;

	/** A fragment found by its trigger is to be shown or said now (after its delay). */
	FOnStoryFragmentPresented OnFragmentPresented;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	void HandleTrigger(const FGameplayTag& EventTag, const FEventContext& Context);
	void Present(FName FragmentId);
	void Teach(const FGameplayTagContainer& Knowledge, AActor* Who) const;
	void CancelPresentations();
	UGameplayEventBus* GetBus() const;

	UPROPERTY(Transient)
	mutable TObjectPtr<UStoryArchiveAsset> Archive;

	FStorySaveData Data;

	TArray<TPair<FGameplayTag, FDelegateHandle>> Subscriptions;
	TArray<FTimerHandle> Pending;
};
