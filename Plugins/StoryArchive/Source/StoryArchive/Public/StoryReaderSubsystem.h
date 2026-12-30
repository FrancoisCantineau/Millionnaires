#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "StoryPageWidget.h"
#include "Subsystems/WorldSubsystem.h"
#include "StoryReaderSubsystem.generated.h"

struct FStoryFragment;

/**
 * Shows one page at a time over the game. The game goes on: no pause, no cursor, the player can look around. The
 * page goes away when the reader walks off, reads something else, or when an event of Project Settings > Story
 * Archive > Close Events comes. One that opened by itself also goes after the time to read it.
 */
UCLASS()
class STORYARCHIVE_API UStoryReaderSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UStoryReaderSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Source: what is read (the page closes when the reader leaves it). Null: closes by itself. */
	UFUNCTION(BlueprintCallable, Category = "Story|Reader")
	void ShowPage(const FStoryPage& Page, AActor* Source = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Story|Reader")
	void ClosePage();

	UFUNCTION(BlueprintPure, Category = "Story|Reader")
	bool IsPageShown() const { return Widget != nullptr; }

	/** The page on screen is the one of Source. */
	UFUNCTION(BlueprintPure, Category = "Story|Reader")
	bool IsReading(const AActor* Source) const { return Widget && Source && PageSource.Get() == Source; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandlePresented(const FStoryFragment& Fragment);

	UPROPERTY(Transient)
	TObjectPtr<UStoryPageWidget> Widget;

	TWeakObjectPtr<AActor> PageSource;
	FVector OpenedAt = FVector::ZeroVector;
	/** Pages without a source. <0 = none running. */
	float SecondsLeft = -1.f;

	FDelegateHandle PresentedHandle;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Subscriptions;
};
