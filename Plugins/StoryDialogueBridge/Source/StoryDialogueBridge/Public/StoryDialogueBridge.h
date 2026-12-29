#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StoryDialogueBridge.generated.h"

class UStorySubsystem;
struct FStoryFragment;

/** PROJECT GLUE: says the Spoken lines of a fragment on the radio (UCommsSubsystem) when it is presented. */
UCLASS()
class STORYDIALOGUEBRIDGE_API UStoryDialogueBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandlePresented(const FStoryFragment& Fragment);

	TWeakObjectPtr<UStorySubsystem> BoundStory;
	FDelegateHandle PresentedHandle;
};
