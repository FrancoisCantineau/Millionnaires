#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "StoryPageWidget.generated.h"

/** What a page shows. */
USTRUCT(BlueprintType)
struct STORYARCHIVE_API FStoryPage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FText Author;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FText Date;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FText Body;

	/** Last line, small ("Walk away to put it down"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	FText Footer;

	/** Something noticed, not held: shown on the side, white on dark. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Page")
	bool bNoticed = false;
};

/**
 * The page on screen. The bare C++ class builds a plain sheet. A Widget Blueprint based on it with its own root
 * widget draws its own, from Page, when OnPageShown comes.
 */
UCLASS(Blueprintable)
class STORYARCHIVE_API UStoryPageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Before AddToViewport. */
	void SetPage(const FStoryPage& InPage) { Page = InPage; }

	UPROPERTY(BlueprintReadOnly, Category = "Page")
	FStoryPage Page;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Page")
	void OnPageShown();
};
