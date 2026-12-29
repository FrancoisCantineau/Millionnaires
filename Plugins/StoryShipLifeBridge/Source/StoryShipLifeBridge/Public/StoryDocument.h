#pragma once

#include "CoreMinimal.h"
#include "ReadableDocument.h"
#include "StoryDocument.generated.h"

/**
 * A note, an object or a recorder of the story, placed in the level: set Fragment Id and a mesh, its words come from
 * the story archive (Project Settings > Game > Story Archive). Reading it finds the fragment.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Story Document"))
class STORYSHIPLIFEBRIDGE_API AStoryDocument : public AReadableDocument
{
	GENERATED_BODY()

public:
	/** The fragment, by id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FName FragmentId;

	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;

private:
	/** A recorder: listened to even without a recorded Voice (its words are written). */
	bool bHeard = false;
};
